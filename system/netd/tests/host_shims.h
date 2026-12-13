/* Prototypes for the platform hooks in netd_mbedtls_config.h, which netd gets from
 * port/netd_libc.h on the iPod. Force-included into every file of the host test. */
#ifndef HOST_SHIMS_H
#define HOST_SHIMS_H
#include <stddef.h>
#include <stdio.h>
int       netd_snprintf(char *s, size_t n, const char *fmt, ...);
void      netd_abort(int status);
int       netd_fprintf(void *stream, const char *fmt, ...);
long long netd_time(long long *t);
#endif
