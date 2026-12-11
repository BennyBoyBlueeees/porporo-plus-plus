from porporo.Uxn import *

def load_sym(f):
    r={"maxlen":0}
    a=list(f.read())
    a.reverse()
    while len(a)>0:
        addr=a.pop()
        addr<<=8
        addr|=a.pop()
        name=""
        while (char:=a.pop())!=0:
            name+=chr(char)
        r[hex(addr)]=name
        r["maxlen"]=max(r["maxlen"],len(name))
    return r

a=Varvara()
with open("opctest.rom.sym","rb") as f:
    w=load_sym(f)
    print(w)
with open("opctest.rom","rb") as f:
    a.load(f.read())
#a.symbols=w
a.uxn.set_pc(a.uxn.page_program)
while not a.uxn.halted:
    a.uxn.step()
#    if hex(a.pc) in w:
#        print(w[hex(a.pc)],end="\t")
#    else:
#        print(" "*w["maxlen"],end="\t")
#    print(a)
print(list(a.uxn.ram[0x100:0x110]))
