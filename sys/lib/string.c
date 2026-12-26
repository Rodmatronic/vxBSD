#include <kernel/types.h>
#include <kernel/x86.h>
#include <kernel/kernel.h>
#include <kernel/errno.h>
#include <kernel/var.h>

#define BITOP(a,b,op) \
((a)[(size_t)(b)/(8*sizeof *(a))] op (size_t)1<<((size_t)(b)%(8*sizeof *(a))))
#define ALIGN (sizeof(size_t))
#define ONES ((size_t)-1/UCHAR_MAX)
#define HIGHS (ONES * (UCHAR_MAX/2+1))
#define HASZERO(x) (((x)-ONES) & ~(x) & HIGHS)
#define UCHAR_MAX 255
#define ULLONG_MAX (~(unsigned long long)0) /* 0xFFFFFFFFFFFFFFFF */

int isspace(int c){
	return c == ' ' || (unsigned)c-'\t' < 5;
}

int isdigit(int c){
	return (unsigned)c-'0' < 10;
}

int isalpha(int c){
	return ((unsigned)c|32)-'a' < 26;
}

int isupper(int c){
	return (unsigned)c-'A' < 26;
}

// https://github.com/gcc-mirror/gcc/blob/master/libiberty/strtoull.c
unsigned long long strtoull(const char *nptr, char **endptr, register int base){
	register const char *s = nptr;
	register unsigned long long acc;
	register int c;
	register unsigned long long cutoff;
	register int neg = 0, any, cutlim;

	/*
	 * See strtol for comments as to the logic used.
	 */
	do {
		c = *s++;
	} while (isspace(c));
	if (c == '-') {
		neg = 1;
		c = *s++;
	} else if (c == '+')
		c = *s++;
	if ((base == 0 || base == 16) &&
		c == '0' && (*s == 'x' || *s == 'X')) {
		c = s[1];
	s += 2;
	base = 16;
		}
		if (base == 0)
			base = c == '0' ? 8 : 10;
	cutoff = (unsigned long long)ULLONG_MAX / (unsigned long long)base;
	cutlim = (unsigned long long)ULLONG_MAX % (unsigned long long)base;
	for (acc = 0, any = 0;; c = *s++) {
		if (isdigit(c))
			c -= '0';
		else if (isalpha(c))
			c -= isupper(c) ? 'A' - 10 : 'a' - 10;
		else
			break;
		if (c >= base)
			break;
		if (any < 0 || acc > cutoff || (acc == cutoff && c > cutlim))
			any = -1;
		else {
			any = 1;
			acc *= base;
			acc += c;
		}
	}
	if (any < 0) {
		acc = ULLONG_MAX;
		return -ERANGE;
	} else if (neg)
		acc = -acc;
	if (endptr != 0)
		*endptr = (char *) (any ? s - 1 : nptr);
	return (acc);
}

char *trim_whitespace(char *str){
	char *end;

	while(isspace((unsigned char)*str))
		str++;
	if(*str == 0)
		return str;
	end = str + strlen(str) - 1;
	while(end > str && isspace((char)*end))
		end--;
	end[1] = '\0';
	return str;
}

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

size_t strspn(const char *s, const char *c){
	const char *a = s;
	size_t byteset[32/sizeof(size_t)] = { 0 };

	if (!c[0]) return 0;
	if (!c[1]) {
		for (; *s == *c; s++);
		return s-a;
	}

	for (; *c && BITOP(byteset, *(unsigned char *)c, |=); c++);
	for (; *s && BITOP(byteset, *(unsigned char *)s, &); s++);
	return s-a;
}

char *strtok(char *restrict s, const char *restrict sep){
	static char *p;
	if (!s && !(s = p)) return NULL;
	s += strspn(s, sep);
	if (!*s) return p = 0;
	p = s + strcspn(s, sep);
	if (*p) *p++ = 0;
	else p = 0;
	return s;
}

char *strtok_r(char *restrict s, const char *restrict sep, char **restrict p){
	if (!s && !(s = *p)) return NULL;
	s += strspn(s, sep);
	if (!*s) return *p = 0;
	*p = s + strcspn(s, sep);
	if (**p) *(*p)++ = 0;
	else *p = 0;
	return s;
}

char *strchr(const char *s, int c){
	size_t *w, k;

	c = (unsigned char)c;
	if (!c) return (char *)s + strlen(s);

	for (; (uintptr_t)s % ALIGN; s++)
		if (!*s || *(unsigned char *)s == c) return (char *)s;
	k = ONES * c;
	for (w = (void *)s; !HASZERO(*w) && !HASZERO(*w^k); w++);
	for (s = (void *)w; *s && *(unsigned char *)s != c; s++);
	return (char *)s;
}

size_t strcspn(const char *s, const char *c){
	const char *a = s;
	size_t byteset[32/sizeof(size_t)];

	if (!c[0] || !c[1]) return strchr(s, *c)-a;

	memset(byteset, 0, sizeof byteset);
	for (; *c && BITOP(byteset, *(unsigned char *)c, |=); c++);
	for (; *s && !BITOP(byteset, *(unsigned char *)s, &); s++);
	return s-a;
}

/*
	memset can be optimized for x86 cpus like here:
void* memset(void *dst, int c, unsigned int n){
	if ((int)dst%4 == 0 && n%4 == 0){
		c &= 0xFF;
		stosl(dst, (c<<24)|(c<<16)|(c<<8)|c, n/4);
	} else
		stosb(dst, c, n);
	return dst;
}
	but for readability I am leaving it generic.
*/

void *memset(void *s, int c, uint32_t count){
	char *xs = s;

	while (count--)
		*xs++ = c;
	return s;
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
#if ARCH == ARCH_X86
			__asm__ volatile (
				"rep movsb"
				: "+D"(d), "+S"(s), "+c"(n)
				:
				: "memory"
			);
#endif
			while (n-- > 0)
				*d++ = *s++;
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
