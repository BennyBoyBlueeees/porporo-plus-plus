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

device_deo={
    0x10: lambda a: print("R!!!!"),
    0x18: lambda a: print(chr(a),end="")
}

a=Uxn(deo=device_deo)
#with open("opctest.rom.sym","rb") as f:
#    w=load_sym(f)
with open("opctest.rom","rb") as f:
    a.load_file(f)
#a.symbols=w
a.run(0x100)
