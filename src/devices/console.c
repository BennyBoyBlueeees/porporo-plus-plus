#include <stdio.h>

#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

#include "../uxn.h"

#define CONSOLE_STD 0x1
#define CONSOLE_ARG 0x2
#define CONSOLE_EOA 0x3
#define CONSOLE_END 0x4

static unsigned int
console_input(Uxn *u, int c, unsigned int type)
{
	u->dev[0x12] = c, u->dev[0x17] = type;
	if(PEEK2(&u->dev[0x10]))
		uxn_eval(u,PEEK2(&u->dev[0x10]));
	return type != CONSOLE_END;
}

/* clang-format off */

void console_deo_vector(Uxn *u, Varvara *v) { }
void console_deo_stdout(Uxn *u, Varvara *v) { fputc(u->dev[0x18], stdout), fflush(stdout); }
void console_deo_stderr(Uxn *u, Varvara *v) { fputc(u->dev[0x19], stderr), fflush(stderr); }
void console_deo_hb(Uxn *u, Varvara *v) { fprintf(stderr, "%02x", u->dev[0x1a]); }
void console_deo_lb(Uxn *u, Varvara *v) { fprintf(stderr, "%02x", u->dev[0x1b]); }