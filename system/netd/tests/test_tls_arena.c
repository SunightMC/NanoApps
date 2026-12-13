/*
 * Host test for netd's lazily allocated TLS memory (netd_tls.c). It builds the real
 * netd_tls.c and Mbed TLS with netd's configuration, and replaces the iPod side with a
 * fake host whose heap can be told to run short.
 *   make -C tests tls
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "netd_tls.h"
#include "netd_log.h"

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

/* ---- What netd_tls.c expects from the rest of netd and from lwIP ------------------------ */

uint32_t fw_now_ms(void) { static uint32_t t; return t += 5; }

static unsigned nomem_logs, init_logs;
void netd_log(const char *tag, uint32_t a, uint32_t b)
{
    (void)a; (void)b;
    if (!strncmp(tag, "TLSNOMEM", 8)) nomem_logs++;
    if (!strncmp(tag, "TLSINIT ", 8) && a == 1) init_logs++;
}

int netd_errno;
void netd_assert_failed(const char *m, int l, const char *f) { printf("assert %s %s:%d\n", m, f, l); abort(); }

int lwip_send(int s, const void *d, size_t n, int f) { (void)s; (void)d; (void)f; return (int)n; }
int lwip_recv(int s, void *d, size_t n, int f) { (void)s; (void)d; (void)n; (void)f; return -1; }

/* ---- Fake iPod host --------------------------------------------------------------------- */

static int       heap_short;            /* 1: alloc returns 0, as when the OS heap is full */
static unsigned  allocs, releases;
static uint32_t  last_size;
static void     *last_block;

static void *host_alloc(uint32_t size)
{
    allocs++;
    last_size = size;
    if (heap_short)
        return 0;
    last_block = malloc(size);
    return last_block;
}

static void host_release(void *p)
{
    releases++;
    CHECK(p == last_block);
    free(p);
    last_block = 0;
}

static uint32_t host_time(void) { return 1767225600u; }          /* 2026-01-01 */
static void host_entropy(uint8_t *out, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
        out[i] = (uint8_t)(rand() >> 7);
}
static uint32_t host_read(const char *p, void *b, uint32_t m) { (void)p; (void)b; (void)m; return 0; }
static void host_trace(const char *t, uint32_t a, uint32_t b) { (void)t; (void)a; (void)b; }

static hb_netd_host_t host(uint32_t version)
{
    hb_netd_host_t h;
    memset(&h, 0, sizeof h);
    h.magic = HB_NETD_HOST_MAGIC;
    h.version = version;
    h.trace = host_trace;
    h.unix_time = host_time;
    h.entropy = host_entropy;
    h.read_file = host_read;
    h.alloc = host_alloc;
    h.release = host_release;
    return h;
}

/* A first call opens the TLS context. The handshake cannot finish with no server, but the
 * context is set up before that, so a result other than "no memory" shows it came up. */
static int open_one(void)
{
    int id = netd_tls_open(3, "example.com");
    if (id >= 0)
        netd_tls_close(id);
    return id;
}

int main(void)
{
    hb_netd_host_t h4 = host(4), h3 = host(3);

    /* Nothing is allocated until an app opens TLS. */
    netd_tls_set_host(&h4);
    CHECK(allocs == 0);

    /* A short heap fails the call, allocates nothing, and is not remembered as permanent. */
    heap_short = 1;
    CHECK(open_one() == -HB_ENOMEM);
    CHECK(allocs == 1 && last_size == 144 * 1024);
    CHECK(nomem_logs == 1);
    CHECK(releases == 0);

    /* Once the heap has room, the same call works and allocates exactly one block. */
    heap_short = 0;
    CHECK(open_one() != -HB_ENOMEM);
    CHECK(allocs == 2 && last_block != 0);
    CHECK(init_logs == 1);

    /* Later connections reuse that block. */
    CHECK(open_one() != -HB_ENOMEM);
    CHECK(allocs == 2);

    /* Release gives the block back once, and a second release does nothing. */
    netd_tls_close_all();
    netd_tls_release();
    CHECK(releases == 1 && last_block == 0);
    netd_tls_release();
    CHECK(releases == 1);

    /* After a release the next connection takes a fresh block and sets up again. */
    CHECK(open_one() != -HB_ENOMEM);
    CHECK(allocs == 3 && last_block != 0);
    CHECK(init_logs == 2);
    netd_tls_close_all();
    netd_tls_release();
    CHECK(releases == 2);

    /* A host older than version 4 has no alloc: TLS is refused, and stays refused. */
    netd_tls_set_host(&h3);
    CHECK(open_one() == -HB_ETLS_NOENT);
    CHECK(allocs == 3);

    printf(failures ? "%d FAILED\n" : "all passed\n", failures);
    return failures != 0;
}
