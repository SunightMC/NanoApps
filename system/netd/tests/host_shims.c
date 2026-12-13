/* The few functions netd_mbedtls_config.h routes Mbed TLS through that netd provides in
 * port/netd_libc.c on the iPod; the host test backs them with the host's libc. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

int netd_snprintf(char *s, size_t n, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vsnprintf(s, n, fmt, ap);
    va_end(ap);
    return r;
}

void netd_abort(int status) { exit(status); }

int netd_fprintf(void *stream, const char *fmt, ...)
{
    (void)stream; (void)fmt;
    return 0;
}
