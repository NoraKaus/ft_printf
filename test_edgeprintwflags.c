/* Edge-case tests for ft_printf.
** Compares output bytes AND return value against the real printf.
** Build (from your project folder):
**   cc -g -fsanitize=address -I. test_edge.c <your .c files except main.c>
*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#include "ft_printf.h"

#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#pragma GCC diagnostic ignored "-Wformat-security"
#pragma GCC diagnostic ignored "-Wformat-overflow"
#pragma GCC diagnostic ignored "-Wformat-zero-length"
#pragma GCC diagnostic ignored "-Wnonnull"

#define CAP 16384

typedef struct s_cap
{
	char	buf[CAP];
	ssize_t	len;
	int		ret;
}	t_cap;

static int	g_tmp;
static int	g_saved;
static int	g_pass;
static int	g_fail;

static void	start_capture(void)
{
	fflush(stdout);
	g_saved = dup(1);
	if (ftruncate(g_tmp, 0) < 0 || lseek(g_tmp, 0, SEEK_SET) < 0)
		exit(1);
	dup2(g_tmp, 1);
}

static void	end_capture(t_cap *c, int ret)
{
	fflush(stdout);
	dup2(g_saved, 1);
	close(g_saved);
	c->ret = ret;
	c->len = pread(g_tmp, c->buf, CAP - 1, 0);
	if (c->len < 0)
		c->len = 0;
}

static void	show(const char *label, t_cap *c)
{
	ssize_t	i;

	fprintf(stderr, "    %-8s ret=%-4d |", label, c->ret);
	i = 0;
	while (i < c->len && i < 200)
	{
		if (c->buf[i] == '\0')
			fprintf(stderr, "\\0");
		else if (c->buf[i] == '\n')
			fprintf(stderr, "\\n");
		else
			fprintf(stderr, "%c", c->buf[i]);
		i++;
	}
	if (c->len > 200)
		fprintf(stderr, "...(%zd bytes)", c->len);
	fprintf(stderr, "|\n");
}

static void	report(const char *call, t_cap *std, t_cap *mine)
{
	if (std->len == mine->len && std->ret == mine->ret
		&& memcmp(std->buf, mine->buf, std->len) == 0)
	{
		g_pass++;
		return ;
	}
	g_fail++;
	fprintf(stderr, "FAIL  %s\n", call);
	show("printf", std);
	show("ft_printf", mine);
}

#define CHECK(...) do { \
	t_cap a; t_cap b; int r1; int r2; \
	start_capture(); r1 = printf(__VA_ARGS__); end_capture(&a, r1); \
	start_capture(); r2 = ft_printf(__VA_ARGS__); end_capture(&b, r2); \
	report(#__VA_ARGS__, &a, &b); } while (0)

static void	section(const char *name)
{
	fprintf(stderr, "--- %s\n", name);
}

static void	test_flag_parsing(void)
{
	section("flag parsing: repeated / reordered / odd combinations");
	CHECK("%--5d|", 42);
	CHECK("%++d|", 42);
	CHECK("%  d|", 42);
	CHECK("%-+d|", 42);
	CHECK("%+ d|", 42);
	CHECK("%- 5d|", 42);
	CHECK("%0-5d|", 42);
	CHECK("%-05d|", 42);
	CHECK("%00005d|", 42);
	CHECK("%+05d|", 42);
	CHECK("%+05d|", -42);
	CHECK("% 05d|", 42);
	CHECK("%#-#8x|", 42);
	CHECK("%5.d|", 42);
	CHECK("%.d|", 42);
	CHECK("%.d|", 0);
	CHECK("%-5.3d|", 42);
	CHECK("%10.5d|", -42);
	CHECK("%05.3d|", 42);
	CHECK("%5000d|", 42);
	CHECK("%-5000d|", 42);
}

static void	test_signed(void)
{
	section("%d / %i extremes");
	CHECK("%d|%i|", INT_MIN, INT_MAX);
	CHECK("%+d|%+d|", INT_MIN, INT_MAX);
	CHECK("%20d|%-20d|%020d|", INT_MIN, INT_MIN, INT_MIN);
	CHECK("%.15d|", INT_MIN);
	CHECK("% d|% d|", INT_MAX, INT_MIN);
	CHECK("%+d|% d|", 0, 0);
	CHECK("%05d|%-5d|%5d|", 0, 0, 0);
	CHECK("%.3d|%.3d|", 0, -7);
	CHECK("%08.5d|%-8.5d|%8.5d|", -42, -42, -42);
	section("%d with value 0 and precision 0 (prints no digits)");
	CHECK("[%.0d]|[%+.0d]|[% .0d]|", 0, 0, 0);
	CHECK("[%5.0d]|[%-5.0d]|[%05.0d]|", 0, 0, 0);
	CHECK("[%.0d]|[%.0d]|", 5, -5);
}

static void	test_unsigned_hex(void)
{
	section("%u extremes");
	CHECK("%u|%u|%u|", 0, UINT_MAX, -1);
	CHECK("%+u|% u|", 42, 42);
	CHECK("%10u|%-10u|%010u|%.5u|", 42, 42, 42, 42);
	CHECK("[%.0u]|[%.0u]|[%5.0u]|", 0, 7, 0);
	section("%x / %X with value 0 (likely trouble spot)");
	CHECK("%x|%X|", 0, 0);
	CHECK("[%5x]|[%-5x]|[%05x]|", 0, 0, 0);
	CHECK("[%.3x]|[%.3u]|", 0, 0);
	CHECK("[%.0x]|[%5.0x]|[%-5.0x]|[%.0X]|", 0, 0, 0, 0);
	CHECK("[%#x]|[%#X]|[%#5x]|[%#-5x]|[%#05x]|", 0, 0, 0, 0, 0);
	CHECK("[%#.0x]|[%#5.0x]|[%#.3x]|", 0, 0, 0);
	section("%x / %X non-zero");
	CHECK("%x|%X|%x|%x|", UINT_MAX, UINT_MAX, -1, INT_MIN);
	CHECK("%#x|%#X|%#x|", 42, 42, UINT_MAX);
	CHECK("%#08x|%#8x|%-#8x|%#-8.4x|", 255, 255, 255, 255);
	CHECK("%#.5x|%#10.5x|%#010x|", 255, 255, 255);
	CHECK("%+x|% x|%+X|", 255, 255, 255);
}

static void	test_chars(void)
{
	section("%c and %%");
	CHECK("%c|%c|%c|", 'a', '\0', 255);
	CHECK("[%5c]|[%-5c]|[%5c]|[%-5c]|", 'a', 'a', '\0', '\0');
	CHECK("[%1c]|[%-1c]|", 'a', 'a');
	CHECK("%%|%%%%|%%%d%%|", 42);
	CHECK("100%%");
	CHECK("%%%%%%");
}

static void	test_strings(void)
{
	section("%s");
	CHECK("[%s]|[%5s]|[%-5s]|", "", "", "");
	CHECK("[%.0s]|[%.s]|[%5.0s]|[%-5.0s]|", "hello", "hello", "hello", "hello");
	CHECK("[%.3s]|[%.5s]|[%.10s]|", "hello", "hello", "hello");
	CHECK("[%2s]|[%5s]|[%10s]|[%-10s]|", "hello", "hello", "hello", "hello");
	CHECK("[%10.3s]|[%-10.3s]|[%3.10s]|", "hello", "hello", "hello");
	CHECK("[%s]|", "has\ttab and %d inside");
	section("%s with NULL (precision rules)");
	CHECK("[%s]|[%3s]|[%10s]|[%-10s]|", NULL, NULL, NULL, NULL);
	CHECK("[%.0s]|[%.2s]|[%.5s]|", NULL, NULL, NULL);
	CHECK("[%.6s]|[%.7s]|[%.100s]|", NULL, NULL, NULL);
	CHECK("[%10.2s]|[%10.6s]|[%-10.6s]|", NULL, NULL, NULL);
}

static void	test_pointers(void)
{
	int	x;

	x = 42;
	section("%p");
	CHECK("%p|%p|%p|", (void *)&x, (void *)1, (void *)-1);
	CHECK("%p|", (void *)LONG_MIN);
	CHECK("[%20p]|[%-20p]|[%3p]|", (void *)&x, (void *)&x, (void *)&x);
	section("%p with NULL and width");
	CHECK("[%p]|[%3p]|[%5p]|", NULL, NULL, NULL);
	CHECK("[%10p]|[%-10p]|", NULL, NULL);
}

static void	test_mixed(void)
{
	int	x;

	x = 1;
	section("many conversions / argument order / long output");
	CHECK("%d%d%d|", 1, 2, 3);
	CHECK("%s%s%s|", "a", "b", "c");
	CHECK("%c%c%c|", 'x', 'y', 'z');
	CHECK("%d %s %c %x %X %u %p|", -1, "s", 'c', 255, 255, 7, (void *)&x);
	CHECK("a%db%sc%cd%%e%xf|", 1, "two", '3', 255);
	CHECK("%5d|%-5d|%05d|%.3d|%+d|% d|", 7, 7, 7, 7, 7, 7);
	CHECK("no conversions at all\n");
	CHECK("");
	CHECK("%s", "a fairly long string repeated to cross any small internal "
		"buffer sizes: 0123456789 0123456789 0123456789 0123456789 0123456789");
	CHECK("%2000s|%-2000s|", "x", "y");
}

static void	test_write_error(void)
{
	int	saved;
	int	full;
	int	ret;

	section("write errors (stdout full): ft_printf must return -1");
	full = open("/dev/full", O_WRONLY);
	if (full < 0)
	{
		fprintf(stderr, "    skipped (/dev/full not available)\n");
		return ;
	}
	fflush(stdout);
	saved = dup(1);
	dup2(full, 1);
	ret = ft_printf("hello %d\n", 42);
	dup2(saved, 1);
	close(saved);
	close(full);
	if (ret == -1)
		g_pass++;
	else
	{
		g_fail++;
		fprintf(stderr, "FAIL  write to /dev/full returned %d, expected -1\n",
			ret);
	}
}

int	main(void)
{
	g_tmp = fileno(tmpfile());
	test_flag_parsing();
	test_signed();
	test_unsigned_hex();
	test_chars();
	test_strings();
	test_pointers();
	test_mixed();
	test_write_error();
	fprintf(stderr, "\n%d passed, %d failed\n", g_pass, g_fail);
	return (g_fail != 0);
}
