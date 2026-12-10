from porporo.Uxn import *

def load_sym(f):
    r={"maxlen":0}
    a=list(f.read())
    a.reverse()
    print()
    while len(a)>0:
        addr=a.pop()
        addr<<=8
        addr|=a.pop()
        print(addr)
        name=""
        while (char:=a.pop())!=0:
            name+=chr(char)
        r[addr]=name
        r["maxlen"]=max(r["maxlen"],len(name))
    return r

a=Varvara()
#with open("opctest.rom.sym","rb") as f:
#    w=load_sym(f)
with open("TEST.rom","rb") as f:
    a.load(f.read())
#a.symbols=w
a.run(0x100)
