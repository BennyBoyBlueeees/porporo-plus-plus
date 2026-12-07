#define _XOPEN_SOURCE 500
#include <stdio.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef _WIN32
#include <libiberty/libiberty.h>
#define realpath(s, dummy) lrealpath(s)
#define DIR_SEP_CHAR '\\'
#define DIR_SEP_STR "\\"
#define pathcmp(path1, path2, length) strncasecmp(path1, path2, length) /* strncasecmp provided by libiberty */
#define notdriveroot(file_name) (file_name[0] != DIR_SEP_CHAR && ((strlen(file_name) > 2 && file_name[1] != ':') || strlen(file_name) <= 2))
#else
#define DIR_SEP_CHAR '/'
#define DIR_SEP_STR "/"
#define pathcmp(path1, path2, length) strncmp(path1, path2, length)
#define notdriveroot(file_name) (file_name[0] != DIR_SEP_CHAR)
#endif

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#include "../uxn.h"
#include "file.h"
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

static unsigned int
put_text(Uxn *ux, Varvara *v,Uint8 *dest, unsigned int *length, const char *text)
{
	Uint8 *anchor = dest;
	while(*text && *length) {
		*dest = *text++, dest++;
		*length = *length - 1;
	}
	*dest = 0;
	return dest - anchor;
}

static unsigned int
put_size(Uxn *ux, Varvara *v,Uint8 *dest, unsigned int *length, unsigned int len, unsigned int size)
{
	unsigned int i;
	for(i = 0, dest += len; i < len && *length; i++) {
		*(--dest) = "0123456789abcdef"[(Uint8)(size & 0xf)];
		size >>= 4;
		*length = *length - 1;
	}
	return len;
}

static unsigned int
put_fill(Uxn *ux, Varvara *v,Uint8 *dest, unsigned int *length, unsigned int len, char c)
{
	unsigned int i;
	for(i = 0; i < len && *length; i++) {
		*dest++ = c;
		*length = *length - 1;
	}
	return len;
}

static unsigned int
put_stat(Uxn *ux, Varvara *v,Uint8 *dest, unsigned int *length, unsigned int len, unsigned int size, unsigned int err, unsigned int dir)
{
	unsigned int max = 1 << (len << 2);
	if(dir)
		return put_fill(ux,v,dest, length, len, '-');
	else if(err)
		return put_fill(ux,v,dest, length, len, '!');
	else if(size < max)
		return put_size(ux,v,dest, length, len, size);
	return put_fill(ux,v,dest, length, len, '?');
}

static unsigned int
put_statfile(Uxn *ux, Varvara *v,Uint8 *dest, unsigned int *length, char *pathbuf, unsigned int prefix_len, unsigned int cap, const char *basename)
{
	unsigned int err, dir;
	struct stat st;
	Uint8 *anchor = dest;
	char *p = pathbuf + prefix_len, *end = pathbuf + cap - 1;
	const char *b = basename;
	while(*b && p < end)
		*p++ = *b++;
	*p = 0;
	err = stat(pathbuf, &st);
	dir = !err && S_ISDIR(st.st_mode);
	dest += put_stat(ux,v,dest, length, 4, err ? 0 : st.st_size, err, dir);
	dest += put_text(ux,v,dest, length, "\t");
	dest += put_text(ux,v,dest, length, basename);
	dest += put_text(ux,v,dest, length, dir ? "/\n" : "\n");
	return dest - anchor;
}

static unsigned int
put_fdir(Uxn *ux, Varvara *v,Uint8 *dest, unsigned int *length, const char *filepath, DIR *dir)
{
	static char pathbuf[0x200];
	Uint8 *p = dest, *end = dest + *length - 1;
	struct dirent *de;
	unsigned int prefix_len = 0;
	char c = '/';
	const char *fp = filepath;
	while(*fp && prefix_len < sizeof pathbuf - 1)
		c = *fp++, pathbuf[prefix_len++] = c;
	if(c != '/' && prefix_len < sizeof pathbuf - 1)
		pathbuf[prefix_len++] = '/';
	while((de = readdir(dir)) && p < end) {
		const char *name = de->d_name;
		if(name[0] == '.' && (!name[1] || (name[1] == '.' && !name[2])))
			continue;
		p += put_statfile(ux,v,p, length, pathbuf, prefix_len, sizeof pathbuf, name);
	}
	*p = 0;
	return p - dest;
}

static unsigned int
is_dir_path(Uxn *ux, Varvara *v,const char *p)
{
	const char *end = p;
	while(*end) end++;
	return end > p && end[-1] == '/';
}

static unsigned int
is_dir_real(Uxn *ux, Varvara *v,const char *p)
{
	struct stat st;
	return stat(p, &st) == 0 && S_ISDIR(st.st_mode);
}

static unsigned int
file_write_dir(Uxn *ux, Varvara *v,const char *p)
{
	static char buf[0x200];
	char *s = buf, *end = buf + sizeof buf - 1;
	unsigned int ok = 1;
	while(*p && ok && s < end) {
		*s++ = *p;
		if(*p++ == '/') {
			s[-1] = '\0';
			ok = is_dir_real(ux,v,buf) || mkdir(buf, 0755) == 0;
			s[-1] = '/';
		}
	}
	return ok && !*p;
}

static void
file_reset(Uxn *ux, Varvara *v,unsigned int id)
{
	switch(v->ufs[id].state) {
	case FILE_READ:
	case FILE_WRITE: fclose(v->ufs[id].h.f); break;
	case DIR_READ: closedir(v->ufs[id].h.dir); break;
	default: break;
	}
	v->ufs[id].state = IDLE;
}

static unsigned int
file_open(Uxn *ux, Varvara *v,unsigned int id, unsigned int want_write, Uint8 flags)
{
	UxnFile *u = &v->ufs[id];
	struct stat st;
	if(want_write) {
		if(u->state == FILE_WRITE || u->state == DIR_WRITE)
			return 1;
		file_reset(ux,v,id);
		file_write_dir(ux,v,u->filepath);
		if(is_dir_path(ux,v,u->filepath)) {
			u->state = is_dir_real(ux,v,u->filepath) ? DIR_WRITE : IDLE;
		} else if((u->h.f = fopen(u->filepath, (flags & 0x01) ? "ab" : "wb"))) {
			u->state = FILE_WRITE;
		}
	} else {
		if(u->state == FILE_READ || u->state == DIR_READ)
			return 1;
		file_reset(ux,v,id);
		if(stat(u->filepath, &st) == 0 && S_ISDIR(st.st_mode)) {
			if((u->h.dir = opendir(u->filepath)))
				u->state = DIR_READ;
		} else if((u->h.f = fopen(u->filepath, "rb"))) {
			u->state = FILE_READ;
		}
	}
	return u->state != IDLE;
}

static unsigned int
file_init(Uxn *ux, Varvara *v,unsigned int id, Uint16 addr)
{
	file_reset(ux,v,id);
	v->ufs[id].filepath = (char *)&ux->ram[addr];
	return 0;
}

static unsigned int
file_read(Uxn *ux, Varvara *v,unsigned int id, Uint16 addr, unsigned int len)
{
	void *dest = &ux->ram[addr];
	unsigned int n, length = len;
	if(v->ufs[id].filepath == 0)
		return 0;
	if(addr + len > 0x10000)
		length = 0x10000 - addr;
	if(!file_open(ux,v,id, 0, 0))
		return 0;
	if(v->ufs[id].state == FILE_READ)
		n = fread(dest, 1, length, v->ufs[id].h.f);
	else
		n = put_fdir(ux,v,dest, &length, v->ufs[id].filepath, v->ufs[id].h.dir);
	if(len > 0 && n == 0) file_reset(ux,v,ux->id);
	return n;
}

static unsigned int
file_write(Uxn *ux, Varvara *v,unsigned int id, Uint16 addr, unsigned int len, Uint8 flags)
{
	if(v->ufs[id].filepath == 0)
		return 0;
	if(addr + len > 0x10000)
		len = 0x10000 - addr;
	if(!file_open(ux,v,id, 1, flags))
		return 0;
	if(v->ufs[id].state == FILE_WRITE) {
		unsigned int ret = fwrite(&ux->ram[addr], 1, len, v->ufs[id].h.f);
		return (ret > 0 && fflush(v->ufs[id].h.f) != 0) ? 0 : ret;
	}
	return is_dir_real(ux,v,v->ufs[id].filepath);
}

static unsigned int
file_stat(Uxn *ux, Varvara *v,unsigned int id, Uint16 addr, unsigned int len)
{
	unsigned int err, dir;
	unsigned int length = len;
	struct stat st;
	if(v->ufs[id].filepath == 0)
		return 0;
	if(addr + len > 0x10000)
		len = 0x10000 - addr;
	err = stat(v->ufs[id].filepath, &st);
	dir = !err && S_ISDIR(st.st_mode);
	return put_stat(ux,v,&ux->ram[addr], &length, len, err ? 0 : st.st_size, err, dir);
}

static unsigned int
file_delete(Uxn *ux, Varvara *v,unsigned int id)
{
	if(v->ufs[id].filepath == 0)
		return 0;
	return !unlink(v->ufs[id].filepath);
}

/* IO */
void filea_deo_stat(Uxn *u, Varvara *v) { POKE2(&u->dev[0xa2], file_stat(u, v, 0, PEEK2(&u->dev[0xa4]), PEEK2(&u->dev[0xaa]))); }
void filea_deo_delete(Uxn *u, Varvara *v) { POKE2(&u->dev[0xa2], file_delete(u, v, 0)); }
void filea_deo_name(Uxn *u, Varvara *v) { POKE2(&u->dev[0xa2], file_init(u, v,0, PEEK2(&u->dev[0xa8]))); }
void filea_deo_length(Uxn *u, Varvara *v) { }
void filea_deo_read(Uxn *u, Varvara *v) { POKE2(&u->dev[0xa2], file_read(u, v,0, PEEK2(&u->dev[0xac]), PEEK2(&u->dev[0xaa]))); }
void filea_deo_write(Uxn *u, Varvara *v) { POKE2(&u->dev[0xa2], file_write(u, v,0, PEEK2(&u->dev[0xae]), PEEK2(&u->dev[0xaa]), u->dev[0xa7])); }
void fileb_deo_stat(Uxn *u, Varvara *v) { POKE2(&u->dev[0xb2], file_stat(u, v,1, PEEK2(&u->dev[0xb4]), u->dev[0xba])); }
void fileb_deo_delete(Uxn *u, Varvara *v) { POKE2(&u->dev[0xb2], file_delete(u, v,1)); }
void fileb_deo_name(Uxn *u, Varvara *v) { POKE2(&u->dev[0xb2], file_init(u, v,1, PEEK2(&u->dev[0xb8]))); }
void fileb_deo_length(Uxn *u, Varvara *v) { }
void fileb_deo_read(Uxn *u, Varvara *v) { POKE2(&u->dev[0xb2], file_read(u, v,1, PEEK2(&u->dev[0xbc]), PEEK2(&u->dev[0xba]))); }
void fileb_deo_write(Uxn *u, Varvara *v) { POKE2(&u->dev[0xb2], file_write(u, v,1, PEEK2(&u->dev[0xbe]), PEEK2(&u->dev[0xba]), u->dev[0xb7])); }
