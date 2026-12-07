
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>

#include "uxn.h"

/*
@|Uxn --------------------------------------------------------------- */

#define Lb(o)       stk[r][(Uint8)(_ptr[r]-o)]
#define Lx(m,o,o2)  m ? Lb(o2) << 8 | Lb(o2+1) : Lb(o)
#define Pb(s,v)     stk[s][_ptr[s]++] = v;
#define Px(m,s,v)   if(m) {const int t=(v);Pb(s,t>>8) Pb(s,t)} else Pb(s,v)
#define Lda(m,u,o)  Pb(r,_ram[o]) if(m) Pb(r,_ram[(u)(o+1)])
#define Sta(u,o,v)  if(d) _ram[o]=v>>8, _ram[(u)(o+1)]=v; else _ram[o]=v;
#define MUTE        (void)x;(void)y;(void)z;(void)r;(void)d;

#define OP(opc,X,Y,Z,k1,k2,P) \
	case opc|0x00: { const int d=0,r=0,x=X,y=Y,z=Z; _ptr[r]-=d?k2:k1; P MUTE } break; \
	case opc|0x20: { const int d=1,r=0,x=X,y=Y,z=Z; _ptr[r]-=d?k2:k1; P MUTE } break; \
	case opc|0x40: { const int d=0,r=1,x=X,y=Y,z=Z; _ptr[r]-=d?k2:k1; P MUTE } break; \
	case opc|0x60: { const int d=1,r=1,x=X,y=Y,z=Z; _ptr[r]-=d?k2:k1; P MUTE } break; \
	case opc|0x80: { const int d=0,r=0,x=X,y=Y,z=Z; P MUTE } break; \
	case opc|0xa0: { const int d=1,r=0,x=X,y=Y,z=Z; P MUTE } break; \
	case opc|0xc0: { const int d=0,r=1,x=X,y=Y,z=Z; P MUTE } break; \
	case opc|0xe0: { const int d=1,r=1,x=X,y=Y,z=Z; P MUTE } break;

int
uxn_eval(Uxn *u,Uint16 pc)
{
	Uint8 *const _ram = u->ram, _ptr[2] = {u->wst.ptr, u->rst.ptr};
    Uint8 *stk[]={u->wst.dat, u->rst.dat};
	for(;;)
	switch(_ram[pc++]) {
	/* BRK */ case 0x00: u->wst.ptr = _ptr[0], u->rst.ptr = _ptr[1]; return 1;
	/* JCI */ case 0x20: { const Uint16 a=_ram[pc]<<8|_ram[(Uint16)(pc+1)]; pc+=2; if(stk[0][--_ptr[0]]) pc+=a; } break;
	/* JMI */ case 0x40: { const Uint16 a=_ram[pc]<<8|_ram[(Uint16)(pc+1)]; pc+=2+a; } break;
	/* JSI */ case 0x60: { const Uint16 a=_ram[pc]<<8|_ram[(Uint16)(pc+1)]; pc+=2; Px(1,1,pc); pc+=a; } break;
	/* LIT */ case 0x80: { const Uint8 r=0; Lda(0,Uint16,pc); pc+=1; } break;
	/* LI2 */ case 0xa0: { const Uint8 r=0; Lda(1,Uint16,pc); pc+=2; } break;
	/* LIr */ case 0xc0: { const Uint8 r=1; Lda(0,Uint16,pc); pc+=1; } break;
	/* L2r */ case 0xe0: { const Uint8 r=1; Lda(1,Uint16,pc); pc+=2; } break;
	/* INC */ OP(0x01, Lx(d,1,2), 0,         0,1,2, Px(d,r,x+1))
	/* POP */ OP(0x02, 0,         0,         0,1,2, {})
	/* NIP */ OP(0x03, Lx(d,1,2), 0,         0,2,4, Px(d,r,x))
	/* SWP */ OP(0x04, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,x) Px(d,r,y))
	/* ROT */ OP(0x05, Lx(d,1,2), Lx(d,2,4), Lx(d,3,6),3,6, Px(d,r,y) Px(d,r,x) Px(d,r,z))
	/* DUP */ OP(0x06, Lx(d,1,2), 0,         0,1,2, Px(d,r,x) Px(d,r,x))
	/* OVR */ OP(0x07, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,y) Px(d,r,x) Px(d,r,y))
	/* EQU */ OP(0x08, Lx(d,1,2), Lx(d,2,4), 0,2,4, Pb(r,x==y))
	/* NEQ */ OP(0x09, Lx(d,1,2), Lx(d,2,4), 0,2,4, Pb(r,y!=x))
	/* GTH */ OP(0x0a, Lx(d,1,2), Lx(d,2,4), 0,2,4, Pb(r,y>x))
	/* LTH */ OP(0x0b, Lx(d,1,2), Lx(d,2,4), 0,2,4, Pb(r,y<x))
	/* JMP */ OP(0x0c, Lx(d,1,2), 0,         0,1,2, pc=d?x:pc+(Sint8)x;)
	/* JCN */ OP(0x0d, Lx(d,1,2), Lb((d+2)), 0,2,3, if(y) pc=d?x:pc+(Sint8)x;)
	/* JSR */ OP(0x0e, Lx(d,1,2), 0,         0,1,2, Px(1,!r,pc) pc=d?x:pc+(Sint8)x;)
	/* STH */ OP(0x0f, Lx(d,1,2), 0,         0,1,2, Px(d,!r,x))
	/* LDZ */ OP(0x10, Lx(0,1,1), 0,         0,1,1, Lda(d,Uint8,x))
	/* STZ */ OP(0x11, Lx(0,1,1), Lx(d,2,3), 0,2,3, Sta(Uint8,x,y))
	/* LDR */ OP(0x12, Lx(0,1,1), 0,         0,1,1, Uint16 t=pc+(Sint8)x; Lda(d,Uint16,t))
	/* STR */ OP(0x13, Lx(0,1,1), Lx(d,2,3), 0,2,3, Uint16 t=pc+(Sint8)x; Sta(Uint16,t,y))
	/* LDA */ OP(0x14, Lx(1,2,2), 0,         0,2,2, Lda(d,Uint16,x))
	/* STA */ OP(0x15, Lx(1,2,2), Lx(d,3,4), 0,3,4, Sta(Uint16,x,y))
	/* DEI */ OP(0x16, Lx(0,1,1), 0,         0,1,1, Pb(r,emu_dei(u,x)) if(d) Pb(r,u->dev[(x+d)&0xff]))
	/* DEO */ OP(0x17, Lx(0,1,1), Lx(d,2,3), 0,2,3, if(d) u->dev[x]=y>>8; emu_deo(u,x+d,y);)
	/* ADD */ OP(0x18, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,y+x))
	/* SUB */ OP(0x19, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,y-x))
	/* MUL */ OP(0x1a, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,y*x))
	/* DIV */ OP(0x1b, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,x?y/x:0))
	/* AND */ OP(0x1c, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,y&x))
	/* ORA */ OP(0x1d, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,y|x))
	/* EOR */ OP(0x1e, Lx(d,1,2), Lx(d,2,4), 0,2,4, Px(d,r,y^x))
	/* SFT */ OP(0x1f, Lx(0,1,1), Lx(d,2,3), 0,2,3, Px(d,r,(y>>(x&0xf))<<(x>>4)))
	}
	return 0;
}
