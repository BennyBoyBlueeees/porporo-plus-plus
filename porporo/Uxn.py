#!/usr/bin/env python3

import sys
import ctypes
from porporo import disassembler

def signed(u8):
    return ctypes.c_int8(u8).value

def signed16(u16):
    return ctypes.c_int16(u16).value

class Stack:
    def __init__(self):
        self.array = bytearray(0x100)
        self.view = memoryview(self.array)
        self.ptr = ctypes.c_uint8(0)
        self.kptr = ctypes.c_uint8(0)
        self.k = False

    def push8(self, v):
        self.view[self.ptr.value] = v & 0xff
        self.ptr.value += 1

    def push16(self, v):
        self.view[self.ptr.value] = (v & 0xff00) >> 8
        self.view[self.ptr.value+1] = v & 0xff
        self.ptr.value += 2

    def pop8(self):
        if self.k:
            ptr = self.kptr.value
        else:
            ptr = self.ptr.value
        ptr -= 1
        v = self.view[ptr]
        if self.k:
            self.kptr.value = ptr
        else:
            self.ptr.value = ptr
        return v

    def pop16(self):
        if self.k:
            ptr = self.kptr.value
        else:
            ptr = self.ptr.value
        ptr -= 2
        v = self.view[ptr] << 8
        v |= self.view[ptr+1]
        if self.k:
            self.kptr.value = ptr
        else:
            self.ptr.value = ptr
        return v

    def keep(self, mode):
        self.k = mode
        self.kptr.value = self.ptr.value

    def __repr__(self):
        return str([hex(self.array[i]) for i in range(self.ptr.value)])

class Uxn:
    page_program = 0x100
    def __init__(self):
        self.ram_array = bytearray(0x10000)
        self.ram = memoryview(self.ram_array)
        self.wst = Stack()
        self.rst = Stack()
        self.dev_array = bytearray(0x100)
        self.dev = memoryview(self.dev_array)
        self.pc = 0
        self.halted = False
        self.s = False
        self.r = False
        self.k = False

    def load(self, rom):
        self.ram[Uxn.page_program:Uxn.page_program + len(rom)] = rom

    def eval(self, pc):
        self.halted = False
        self.pc = pc
        while not self.halted:
            self.step()

    def set_pc(self, pc):
        self.pc = pc

    def step(self):
        if self.pc == 0:
            self.halt()
            return
        op = self.ram[self.pc]
        self.pc += 1
        if op == 0:
            self.halt()
            return
        opcode = op & 0x1f
        self.s = True if op & 0x20 else False
        if op & 0x40:
            self.r = True
            self.src = self.rst
            self.dst = self.wst
        else:
            self.r = False
            self.src = self.wst
            self.dst = self.rst
        self.k = True if op & 0x80 else False
        self.src.keep(self.k) # set keep mode and initialize kptr

        if opcode == 0x00:   # LIT
            if self.k:
                self.push(self.src, self.peek(self.pc))
                self.pc += 2 if self.s else 1
            else:
                self.k=False
                self.r=False
                self.s=True
                if op == 0x20:
                    a=self.peek16(self.pc)
                    flag = self.wst.pop8()
                    if flag != 0:
                        self.jump(self.pc+signed16(a)+2)
                    else:
                        self.pc+=2
                if op == 0x40:
                    a=self.peek16(self.pc)
                    self.jump(self.pc+signed16(a)+2)
                if op == 0x60:
                    a=self.peek16(self.pc)
                    self.rst.push16(self.pc+2)
                    self.jump(self.pc+signed16(a)+2)
        elif opcode == 0x01: # INC
            a = self.pop()
            a += 1
            self.push(self.src, a)
        elif opcode == 0x02: # POP
            self.pop()
        elif opcode == 0x03: # NIP
            b = self.pop()
            self.pop()
            self.push(self.src, b)
        elif opcode == 0x04: # SWP
            b = self.pop()
            a = self.pop()
            self.push(self.src, b)
            self.push(self.src, a)
        elif opcode == 0x05: # ROT
            c = self.pop()
            b = self.pop()
            a = self.pop()
            self.push(self.src, b)
            self.push(self.src, c)
            self.push(self.src, a)
        elif opcode == 0x06: # DUP
            a = self.pop()
            self.push(self.src, a)
            self.push(self.src, a)  
        elif opcode == 0x07: # OVR
            b = self.pop()
            a = self.pop()
            self.push(self.src, a)
            self.push(self.src, b)
            self.push(self.src, a)
        elif opcode == 0x08: # EQU
            b = self.pop()
            a = self.pop()
            if a == b:
                self.src.push8(0x01)
            else:
                self.src.push8(0x00)
        elif opcode == 0x09: # NEQ
            b = self.pop()
            a = self.pop()
            if a != b:
                self.src.push8(0x01)
            else:
                self.src.push8(0x00)
        elif opcode == 0x0a: # GTH:
            b = self.pop()
            a = self.pop()
            if a > b:
                self.src.push8(0x01)
            else:
                self.src.push8(0x00)
        elif opcode == 0x0b: # LTH
            b = self.pop()
            a = self.pop()
            if a < b:
                self.src.push8(0x01)
            else:
                self.src.push8(0x00)
        elif opcode == 0x0c: # JMP
            a = self.pop()
            self.jump(a)
        elif opcode == 0x0d: # JCN
            a = self.pop()
            flag = self.src.pop8()
            if flag != 0:
                self.jump(a)
        elif opcode == 0x0e: # JSR
            a = self.pop()
            self.dst.push16(self.pc)
            self.jump(a)
        elif opcode == 0x0f: # STH
            a = self.pop()
            self.push(self.dst, a)
        elif opcode == 0x10: # LDZ
            a = self.src.pop8()
            v = self.peek_zp(a)
            self.push(self.src, v)
        elif opcode == 0x11: # STZ
            a = self.src.pop8()
            v = self.pop()
            self.poke_zp(a, v)
        elif opcode == 0x12: # LDR
            a = signed(self.src.pop8())
            v = self.peek(self.pc + a)
            self.push(self.src, v)
        elif opcode == 0x13: # STR
            a = signed(self.src.pop8())
            v = self.pop()
            self.poke(self.pc + a, v)
        elif opcode == 0x14: # LDA
            a = self.src.pop16()
            v = self.peek(a)
            self.push(self.src, v)
        elif opcode == 0x15: # STA
            a = self.src.pop16()
            v = self.pop()
            self.poke(a, v)
        elif opcode == 0x16: # DEI
            a = self.src.pop8()
            self.push(self.src, self.devr(a))
        elif opcode == 0x17: # DEO
            a = self.src.pop8()
            v = self.pop()
            self.devw(a, v)
        elif opcode == 0x18: # ADD
            b = self.pop()
            a = self.pop()
            self.push(self.src, a + b)
        elif opcode == 0x19: # SUB
            b = self.pop()
            a = self.pop()
            self.push(self.src, a - b)
        elif opcode == 0x1a: # MUL
            b = self.pop()
            a = self.pop()
            self.push(self.src, a * b)
        elif opcode == 0x1b: # DIV
            b = self.pop()
            a = self.pop()
            if b==0:
                a=0
                b=1
            self.push(self.src, a // b)
        elif opcode == 0x1c: # AND
            b = self.pop()
            a = self.pop()
            self.push(self.src, a & b)
        elif opcode == 0x1d: # ORA
            b = self.pop()
            a = self.pop()
            self.push(self.src, a | b)
        elif opcode == 0x1e: # EOR
            b = self.pop()
            a = self.pop()
            self.push(self.src, a ^ b)
        elif opcode == 0x1f: # SFT
            b = self.src.pop8()
            a = self.pop()
            left = (b & 0xf0) >> 4
            right = b & 0x0f
            self.push(self.src, a >> right << left)
        self.pc&=0xffff

    def push(self, stack, v):
        if self.s:
            stack.push16(v)
        else:
            stack.push8(v)

    def pop(self):
        if self.s:
            return self.src.pop16()
        else:
            return self.src.pop8()

    def peek8(self, addr):
        return self.ram[(addr)&0xffff]

    def peek16(self, addr):
        return (self.ram[(addr)&0xffff] << 8) | (self.ram[(addr+1)&0xffff] & 0xff)

    def peek16_zp(self, addr):
        return (self.ram[(addr)&0xff] << 8) | (self.ram[(addr+1)&0xff] & 0xff)

    def peek(self, addr):
        if self.s:
            return self.peek16(addr)
        else:
            return self.peek8(addr)

    def peek_zp(self, addr):
        if self.s:
            return self.peek16_zp(addr)
        else:
            return self.peek8(addr)

    def poke8(self, addr, v):
        self.ram[addr] = v

    def poke16(self, addr, v):
        self.ram[(addr&0xffff)] = (v & 0xff00) >> 8
        self.ram[(addr+1)&0xffff] = v & 0xff


    def poke16_zp(self, addr, v):
        self.ram[(addr&0xff)] = (v & 0xff00) >> 8
        self.ram[(addr+1)&0xff] = v & 0xff

    def poke(self, addr, v):
        if self.s:
            self.poke16(addr, v)
        else:
            self.poke8(addr, v)

    def poke_zp(self, addr, v):
        if self.s:
            self.poke16_zp(addr, v)
        else:
            self.poke8(addr, v)


    def jump(self, a):
        if self.s:
            self.pc = a
        else:
            self.pc += signed(a)

    def devr(self, a):
        v = self.dei(a)
        if self.s:
            v = v << 8 | self.dei((a+1) & 0xff)
        return v

    def devw(self, a, v):
        if self.s:
            self.deo(a, v >> 8)
            self.deo((a + 1) & 0xff, v & 0xff)
        else:
            self.deo(a, v & 0xff)

    def dei(self, a):
        return self.dev[a]

    def deo(self, a, v):
        self.dev[a] = v

    def get_vec(self, a):
        a = a & 0xf0
        return (self.dev[a] << 8) | self.dev[a+1]

    def halt(self):
        self.halted = True

    def __repr__(self):
        res = (f"wst: {self.wst}\n"
               f"rst: {self.rst}\n"
               f"pc: {hex(self.pc)}\n")
        if not self.halted:
            res += f"next instruction: {disassembler.disassemble(self.ram[self.pc:])} ({self.ram[self.pc]:02x})"
        return res
        
class Varvara():
    def __init__(self):
        self.uxn=Uxn()
        self.uxn.deo=lambda a,v: self.deo(self.uxn,a,v)
        self.uxn.dei=lambda a: self.dei(self.uxn,a)
    def dei(self, u, a):
        return Uxn.dei(u,a)

    def deo(self, u, a, v):
        Uxn.deo(u, a, v)
        if a == 0x18:
            sys.stdout.write(chr(v))
    
    def load(self,r):
        self.uxn.load(r)

    def getchar(self):
        c = sys.stdin.read(1)
        if len(c) == 0:
            return False
        self.dev_array[0x12] = ord(c)
        vec = self.get_vec(0x10)
        if vec != 0:
            uxn.eval(vec)
        return True
