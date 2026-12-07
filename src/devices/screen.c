#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

#include "../uxn.h"
#include "screen.h"


/*
Copyright (c) 2021-2023 Devine Lu Linvega, Andrew Alderwick

Permission to use, copy, modify, and distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE.
*/

/* c = !ch ? (color % 5 ? color >> 2 : 0) : color % 4 + ch == 1 ? 0 : (ch - 2 + (color & 3)) % 3 + 1; */

const Uint8 blend_lut[16][2][4] = {
	{{0, 0, 1, 2}, {0, 0, 4, 8}},
	{{0, 1, 2, 3}, {0, 4, 8, 12}},
	{{0, 2, 3, 1}, {0, 8, 12, 4}},
	{{0, 3, 1, 2}, {0, 12, 4, 8}},
	{{1, 0, 1, 2}, {4, 0, 4, 8}},
	{{1, 1, 2, 3}, {4, 4, 8, 12}},
	{{1, 2, 3, 1}, {4, 8, 12, 4}},
	{{1, 3, 1, 2}, {4, 12, 4, 8}},
	{{2, 0, 1, 2}, {8, 0, 4, 8}},
	{{2, 1, 2, 3}, {8, 4, 8, 12}},
	{{2, 2, 3, 1}, {8, 8, 12, 4}},
	{{2, 3, 1, 2}, {8, 12, 4, 8}},
	{{3, 0, 1, 2}, {12, 0, 4, 8}},
	{{3, 1, 2, 3}, {12, 4, 8, 12}},
	{{3, 2, 3, 1}, {12, 8, 12, 4}},
	{{3, 3, 1, 2}, {12, 12, 4, 8}}};
void
screen_change(Screen *scr, Uint16 x1, Uint16 y1, Uint16 x2, Uint16 y2)
{
	if(x1 > scr->w && x2 > x1) return;
	if(y1 > scr->h && y2 > y1) return;
	if(x1 > x2) x1 = 0;
	if(y1 > y2) y1 = 0;
	if(x1 < scr->x1) scr->x1 = x1;
	if(y1 < scr->y1) scr->y1 = y1;
	if(x2 > scr->x2) scr->x2 = x2;
	if(y2 > scr->y2) scr->y2 = y2;
}

void
screen_wipe(Screen *scr)
{
	int i, length = scr->w * scr->h;
	Uint8 *fg = scr->fg, *bg = scr->bg;
	for(i = 0; i < length; i++)
		fg[i] = 0, bg[i] = 0;
}

void
screen_resize(Screen *scr, Uint16 width, Uint16 height)
{
	Uint8 *bg, *fg;
	Uint32 *pixels = NULL;
	if(scr->w == width && scr->h == height)
		return;
	bg = malloc(width * height), fg = malloc(width * height);
	if(bg && fg)
		pixels = realloc(scr->pixels, width * height * sizeof(Uint32));
	if(!bg || !fg || !pixels) {
		free(bg), free(fg);
		return;
	}
	free(scr->bg), free(scr->fg);
	scr->bg = bg, scr->fg = fg;
	scr->pixels = pixels;
	scr->w = width, scr->h = height;
	screen_wipe(scr);
	screen_change(scr, 0, 0, width, height);
}

void
screen_redraw(Screen *scr)
{
	int i, j, o, y;
	Uint8 *fg = scr->fg, *bg = scr->bg;
	Uint16 w = scr->w, h = scr->h;
	Uint16 x1 = scr->x1, y1 = scr->y1;
	Uint16 x2 = scr->x2 > w ? w : scr->x2, y2 = scr->y2 > h ? h : scr->y2;
	Uint32 palette[16], *pixels = scr->pixels;
	scr->x1 = scr->y1 = 0xffff;
	scr->x2 = scr->y2 = 0;
	for(i = 0; i < 16; i++)
		palette[i] = scr->palette[(i >> 2) ? (i >> 2) : (i & 3)];
	for(y = y1; y < y2; y++)
		for(o = y * w, i = x1 + o, j = x2 + o; i < j; i++)
			pixels[i] = palette[fg[i] << 2 | bg[i]];
}

void
system_deo_colorize(Uxn* u, Varvara* v)
{
	unsigned int i, shift, colors[4];
	for(i = 0, shift = 4; i < 4; ++i, shift ^= 4) {
		Uint8
			r = u->dev[0x8 + i / 2] >> shift & 0xf,
			g = u->dev[0xa + i / 2] >> shift & 0xf,
			b = u->dev[0xc + i / 2] >> shift & 0xf;
		colors[i] = 0x0f000000 | r << 16 | g << 8 | b;
		colors[i] |= colors[i] << 4;
	}
	for (i=0; i<4; i++){
		v->screen.palette[i]=colors[i];
	}
}


void
screen_deo_pixel(Uxn* u, Varvara* v)
{
	int rMX = u->dev[0x26] & 0x1, rMY = u->dev[0x26] & 0x2, rMA = (u->dev[0x26] & 0x4) << 1, rML = u->dev[0x26] >> 4, rDX = rMX << 3, rDY = rMY << 2;
	int rX = (Sint16)PEEK2(&u->dev[0x28]), rY = (Sint16)PEEK2(&u->dev[0x2a]), rA = PEEK2(&u->dev[0x2c]);
	int screen_width=v->screen.w,screen_height=v->screen.h, screen_wmar2=screen_width;
	Uint8 *screen_layers[]={v->screen.bg,v->screen.fg};

	const int ctrl = u->dev[0x2e];
	const int hi = ctrl & 0x40;
	const int x = rX < 0 ? 0 : rX, y = rY < 0 ? 0 : rY;
	const Uint8 mask = hi ? 0x1 : 0x0;
	const Uint8 color = (ctrl & 0x3);
	if(x < screen_width && y < screen_height) {
		/* fill mode */
		if(ctrl & 0x80) {
			const int x1 = (ctrl & 0x10) ? 0 : x;
			const int x2 = (ctrl & 0x10) ? x : screen_width-100;
			const int y1 = (ctrl & 0x20) ? 0 : y;
			const int y2 = (ctrl & 0x20) ? y : screen_height-100;
			const int hor = (x2 + 8) - x1;
			const int ver = (y2 + 8) - y1;
			Uint8 *row = &screen_layers[mask][y1 * screen_wmar2 + x1];
			printf("a");
			Uint8 *end = row + ver * screen_wmar2;
			for(; row < end; row += screen_wmar2) {
				Uint8 *dst = row, *dst_end = row + hor;
				while(dst < dst_end)
					*dst = color, dst++;
			}
		}
		/* pixel mode */
		else {
			Uint8 *dst = &screen_layers[mask][(y + 8) * screen_wmar2 + (x + 8)];
			*dst = color;
			if(rMX) u->dev[0x28] += ctrl & 0x10 ? -1 : 1;
			if(rMY) u->dev[0x2a] += ctrl & 0x20 ? -1 : 1;
		}
	}
}

/* AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA */
void
screen_deo_sprite(Uxn* u, Varvara* v)
{
	printf("%d\n",v->u.id);
	Uint8 *dev=u->dev, *ram=u->ram;
	int rMX = u->dev[0x26] & 0x1, rMY = u->dev[0x26] & 0x2, rMA = (u->dev[0x26] & 0x4) << 1, rML = u->dev[0x26] >> 4, rDX = rMX << 3, rDY = rMY << 2;
	int rX = (Sint16)PEEK2(&u->dev[0x28]), rY = (Sint16)PEEK2(&u->dev[0x2a]), rA = PEEK2(&u->dev[0x2c]);
	int screen_width=v->screen.w,screen_height=v->screen.h, screen_wmar2=screen_width+0x10, screen_hmar2=screen_height+0x10;
	Uint8 *screen_layers[]={v->screen.bg,v->screen.fg};

	int k;

	const int ctrl = dev[0x2f];
	const int flipx = ctrl & 0x10, flipy = ctrl & 0x20;
	const int dx = flipx ? -rDY : rDY, dy = flipy ? -rDX : rDX;
	const int row_start = flipx ? 0 : 7, row_delta = flipx ? 1 : -1;
	const int col_start = flipy ? 7 : 0, col_delta = flipy ? -1 : 1;
	const int layer = ctrl & 0x40, layer_mask = layer ? 0x1 : 0x0;
	const int is_2bpp = ctrl >> 7;
	const int addr_incr = rMA << is_2bpp;
	const int stride = screen_width;
	const int blend = ctrl & 0xf;
	const int row_step = dy * stride;
	const Uint8 opaque_mask = blend % 5;
	const Uint8 *table = blend_lut[blend][0];
	int i, j, x = rX, y = rY;
	int row_base = (y) * stride;
	for(i = 0; i <= rML; i++, x += dx, y += dy, rA = (rA + addr_incr) & 0xffff, row_base += row_step) {
		if(x < -8 || y < -8 || x > stride || y > screen_height) continue;
		Uint8 *dst = screen_layers[layer_mask] + row_base + x + 8;
		const Uint8 *col = &ram[rA + col_start];
		if(opaque_mask)
			for(j = 0; j < 8; j++, dst += stride, col += col_delta) {
				Uint8 *d = dst;
				const int ch1 = *col, ch2 = is_2bpp ? (col[8] << 1) : 0;
				int row = row_start;
				for(k = 0; k < 8; k++, d++, row += row_delta) {
					const int color = ((ch1 >> row) & 1) | ((ch2 >> row) & 2);
					*d = table[color];
				}
			}
		else
			for(j = 0; j < 8; j++, dst += stride, col += col_delta) {
				Uint8 *d = dst;
				const int ch1 = *col, ch2 = is_2bpp ? (col[8] << 1) : 0;
				int row = row_start;
				for(k = 0; k < 8; k++, d++, row += row_delta) {
					const int color = ((ch1 >> row) & 1) | ((ch2 >> row) & 2);
					if(color) *d = table[color];
				}
			}
	}
	if(rMX) rX += flipx ? -rDX : rDX;
	if(rMY) rY += flipy ? -rDY : rDY;
}

/* clang-format off */

Uint8 screen_dei_rx(Uxn* u, Varvara* v) { return u->dev[0x29] >> 8; }
Uint8 screen_dei_ry(Uxn* u, Varvara* v) { return u->dev[0x2b] >> 8; }
Uint8 screen_dei_ra(Uxn* u, Varvara* v) { return u->dev[0x2d] >> 8; }
void screen_deo_vector(Uxn* u, Varvara* v) { }
void screen_deo_width(Uxn* u, Varvara* v) { screen_resize(&v->screen,PEEK2(&u->dev[0x22]) & 0xfff, v->screen.h & 0xfff); }
void screen_deo_height(Uxn* u, Varvara* v) { screen_resize(&v->screen,v->screen.w & 0xfff, PEEK2(&u->dev[0x24]) & 0xfff); }
void screen_deo_auto(Uxn* u, Varvara* v) { }
void screen_deo_x(Uxn* u, Varvara* v) {  }
void screen_deo_y(Uxn* u, Varvara* v) { }
void screen_deo_addr(Uxn* u, Varvara* v) { }

/* clang-format on */