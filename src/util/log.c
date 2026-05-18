/* src/util/log.c — printf logger; replaced on AVR by lighter shim */
#include "altnet/util.h"
#include <stdio.h>
#include <stdarg.h>

#if !defined(ALTNET_AVR)
void altnet_log(int level, const char *fmt, ...) {
    static const char *tag[] = { "", "E", "I", "D" };
    va_list ap;
    fprintf(stderr, "[altnet:%s] ", tag[level & 3]);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}
#else
/* AVR: redirect to Serial via weak symbol; final user provides */
__attribute__((weak)) void altnet_log(int level, const char *fmt, ...) {
    (void)level; (void)fmt;
}
#endif
