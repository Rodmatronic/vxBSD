#include <kernel/types.h>
#include <kernel/x86.h>
#include <kernel/kernel.h>
#include <config/config.h>

/* Convert the integer D to a string and save the string in BUF. If
 * BASE is equal to ’d’, interpret that D is decimal, and if BASE is
 * equal to ’x’, interpret that D is hexadecimal. */
void itoa(char *buf, int base, long long d){
	char *p = buf;
	char *p1, *p2;
	long long ud = d;
	int divisor = 10;

	/* If %d is specified and D is minus, put ‘-’ in the head. */
	if (base == 'd' && d < 0){
			*p++ = '-';
			buf++;
			ud = -d;
	} else if (base == 'x')
		divisor = 16;

	/* Divide UD by DIVISOR until UD == 0. */
	do{
		int remainder = ud % divisor;

		*p++ = (remainder < 10) ? remainder + '0' : remainder + 'a' - 10;
	}
	while (ud /= divisor);

	/* Terminate BUF. */
	*p = 0;

	/* Reverse BUF. */
	p1 = buf;
	p2 = p - 1;
	while (p1 < p2){
		char tmp = *p1;
		*p1 = *p2;
		*p2 = tmp;
		p1++;
		p2--;
	}
}

void* memset(void *dst, int c, unsigned int n){
	if ((int)dst%4 == 0 && n%4 == 0){
		c &= 0xFF;
		stosl(dst, (c<<24)|(c<<16)|(c<<8)|c, n/4);
	} else
		stosb(dst, c, n);
	return dst;
}

int memcmp(const void *v1, const void *v2, unsigned int n){
	const u_char *s1, *s2;

	s1 = v1;
	s2 = v2;
	while (n-- > 0){
		if (*s1 != *s2)
			return *s1 - *s2;
		s1++, s2++;
	}

	return 0;
}

void* memmove(void *dst, const void *src, unsigned int n){
	const char *s = src;
	char *d = dst;

	// for efficiency, movsb is used for forward memory moves. Unfortnately
	// not possible backwards
	if (s < d && s + n > d){
		s += n;
		d += n;
		while (n-- > 0)
			*--d = *--s;
	} else {
		if (config.arch == ARCH_I386){
			__asm__ volatile (
				"rep movsb"
				: "+D"(d), "+S"(s), "+c"(n)
				:
				: "memory"
			);
		} else {
			while (n-- > 0)
				*d++ = *s++;
		}
	}

	return dst;
}

// memcpy exists to placate GCC. Use memmove.
void* memcpy(void *dst, const void *src, unsigned int n){
	return memmove(dst, src, n);
}

int strncmp(const char *p, const char *q, unsigned int n){
	while (n > 0 && *p && *p == *q)
		n--, p++, q++;
	if (n == 0)
		return 0;
	return (u_char)*p - (u_char)*q;
}

char* strncpy(char *s, const char *t, int n){
	char *os;

	os = s;
	while (n-- > 0 && (*s++ = *t++) != 0)
		;
	while (n-- > 0)
		*s++ = 0;
	return os;
}

// Like strncpy but guaranteed to NUL-terminate.
char* safestrcpy(char *s, const char *t, int n){
	char *os;

	os = s;
	if (n <= 0)
		return os;
	while (--n > 0 && (*s++ = *t++) != 0)
		;
	*s = 0;
	return os;
}

int strlen(const char *s){
	int n;

	for (n = 0; s[n]; n++)
		;
	return n;
}

char* strncat(char *dest, char *src, int n){
	int i = 0, j;

	while (dest[i] != '\0')
		i++;
	for (j = 0; j < n && src[j] != '\0'; j++, i++)
		dest[i] = src[j];
	dest[i] = '\0';
	return (dest);
}
