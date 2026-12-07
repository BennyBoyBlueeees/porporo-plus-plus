#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

#include "../uxn.h"
#include "screen.h"
#include "system.h"

#define BANKS_CAP (RAM_PAGES*0x10000)

/*
Copyright (c) 2022-2023 Devine Lu Linvega, Andrew Alderwick

Permission to use, copy, modify, and distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE.
*/

char *
scpy(char *src, char *dst, int len)
{
	int i = 0;
	while((dst[i] = src[i]) && i < len - 2)
		i++;
	dst[i] = 0;
	return dst;
}

void
system_print(Stack *s, char *name)
{
	Uint8 i;
	fprintf(stderr, "%s ", name);
	for(i = 0; i < 9; i++) {
		Uint8 pos = s->ptr - 4 + i;
		fprintf(stderr, !pos ? "[%02x]" : i == 4 ? "<%02x>" :
                                                   " %02x ",
			s->dat[pos]);
	}
	fprintf(stderr, "\n");
}

void
system_inspect(Uxn *u)
{
	system_print(&u->wst, "wst");
	system_print(&u->rst, "rst");
}

int
system_error(char *msg, const char *err)
{
	fprintf(stderr, "%s: %s\n", msg, err);
	fflush(stderr);
	return 0;
}

void
system_zero(Uxn *u, int soft)
{
	int i;
	for(i = PAGE_PROGRAM * soft; i < 0x10000; i++)
		u->ram[i] = 0;
	for(i = 0x0; i < 0x100; i++)
		u->dev[i] = 0;
	u->wst.ptr = u->rst.ptr = 0;
}

int
system_boot_img(Uxn *u, Uint8 *img, int length, int soft)
{
	int i;
	system_zero(u, soft);
	for(i = 0; i < length; i++)
		u->ram[i + PAGE_PROGRAM] = img[i];
	return 1;
}

int
system_boot_rom(Varvara *v, Uxn *u, char *filename, int soft)
{
	int l, i = 0;
	FILE *f = fopen(filename, "rb");
	system_zero(u, soft);
	if(!f)
		return system_error("Boot failed", filename);
	l = fread(&u->ram[PAGE_PROGRAM], 0x10000 - PAGE_PROGRAM, 1, f);
	while(l && ++i < RAM_PAGES)
		l = fread(u->ram + 0x10000 * i, 0x10000, 1, f);
	fclose(f);
	scpy(filename, v->rom, 0x40);
	return 1;
}

/* IO */



void
system_deo_expansion(Uxn *u, Varvara *v)
{
	const Uint16 exp = PEEK2(u->dev + 2);
	Uint8 *aptr = u->ram + exp;
	unsigned int cmd = u->ram[exp];
	unsigned int length = PEEK2(aptr + 1);
	unsigned int bank = PEEK2(aptr + 3) * 0x10000;
	unsigned int addr = PEEK2(aptr + 5);
	if(length > 0x10000 - addr)
		length = 0x10000 - addr;
	if(cmd == 0x0) {
		if(bank < BANKS_CAP)
			memset(u->ram + bank + addr, u->ram[exp + 7], length);
	} else if(cmd == 1 || cmd == 2) {
		unsigned int dst_bank = PEEK2(aptr + 7) * 0x10000;
		unsigned int dst_addr = PEEK2(aptr + 9);
		if(length > 0x10000 - dst_addr)
			length = 0x10000 - dst_addr;
		if(bank < BANKS_CAP && dst_bank < BANKS_CAP)
			memmove(u->ram + dst_bank + dst_addr, u->ram + bank + addr, length);
	} else
		fprintf(stderr, "Unknown command: %02x\n", u->ram[exp]);
}


Uint8 system_dei_wst(Uxn *u, Varvara *v) { return u->wst.ptr; }
Uint8 system_dei_rst(Uxn *u, Varvara *v) { return u->rst.ptr; }
void system_deo_wst(Uxn *u, Varvara *v) { u->wst.ptr = u->dev[4]; }
void system_deo_rst(Uxn *u, Varvara *v) { u->rst.ptr = u->dev[5]; }
void system_deo_print(Uxn *u, Varvara *v) { system_print(&u->wst,"WST"), system_print(&u->rst,"RST"); }