/* We build with -nostdlib (no newlib), so cpuz80.c's own memset() calls
 * need a definition from somewhere - this is it. Not pulling in newlib's
 * real memset just for this avoids its syscall-stub requirements (_exit,
 * _sbrk, etc.) for one function we can write directly. */
#include <stddef.h>

void *memset(void *s, int c, size_t n) {
	unsigned char *p = s;
	while (n--) {
		*p++ = (unsigned char)c;
	}
	return s;
}

/* Same reason as memset() above: status_display.c calls memcpy(), and GCC may
 * also emit calls to it for large struct copies. */
void *memcpy(void *restrict dest, const void *restrict src, size_t n) {
	unsigned char *d = dest;
	const unsigned char *s = src;
	while (n--) {
		*d++ = *s++;
	}
	return dest;
}
