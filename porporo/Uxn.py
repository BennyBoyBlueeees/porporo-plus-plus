class Uxn:
	def __init__(self,dei=None,deo=None):
		self.wst=[]
		self.rst=[]
		self.ram=[0 for i in range(65536)]
		self.devices=[0 for i in range(256)]
		self.backup_wst=[]
		self.backup_rst=[]
		self.dei_table=dei
		self.deo_table=deo
		self.symbols={"maxlen":0}
	def us8_2_s8(self,v):
		return v - 256 if v > 127 else v
	def load_file(self,f):
		bytes=f.read()
		for i in range(len(bytes)):
			self.ram[i+0x100]=int(bytes[i])
	def restore_stack(self,r=False):
		if r:
			self.rst=self.backup_rst.copy()
		else:
			self.wst=self.backup_wst.copy()
	def get_stack(self,r=False):
		return self.rst if r else self.wst
	def pop2(self,retur):
		lo=self.get_stack(retur).pop()
		hi=self.get_stack(retur).pop()
		return (hi<<8)|lo
	def push2(self,value,hi=None,retur=False):
		if hi==None:
			self.get_stack(retur).append(value>>8)
			self.get_stack(retur).append(value&255)
		else:
			self.get_stack(retur).append(hi&255)
			self.get_stack(retur).append(value&255)
	def load2(self,addr,retur=False):
		self.get_stack(retur).append(self.ram[addr])
		self.get_stack(retur).append(self.ram[addr+1])
		return (hi<<8)|lo
	def dei(self,p):
		if self.dei_table:
			if p in self.dei_table.keys():
				return self.dei[p](v)
			else:
				return self.devices[p]
		else:
			return self.devices[p]
	def deo(self,p,v):
		if self.deo_table:
			if p in self.deo_table.keys():
				self.deo_table[p](v)
			else:
				self.devices[p]=v
		else:
			self.devices[p]=v
	def run(self,pc):
		while True:
			instr=self.ram[pc]
			opc=pc
			pc+=1
			typ=instr & 0x1f
			short=(instr & 0x20)!=0
			retur=(instr & 0x40)!=0
			keep=(instr & 0x80)!=0
			self.backup_wst=self.wst.copy()
			self.backup_rst=self.rst.copy()
			if typ==0x00:
				if instr==0x00:
					break
				elif instr==0x20:
					hi=self.ram[pc]
					lo=self.ram[pc+1]
					pc+=2
					if self.get_stack(False).pop()!=0:
						pc+=(hi<<8)|lo
				elif instr==0x40:
					hi=self.ram[pc]
					lo=self.ram[pc+1]
					pc+=2
					pc+=(hi<<8)|lo
				elif instr==0x60:
					hi=self.ram[pc]
					lo=self.ram[pc+1]
					self.push2(pc+2,retur=True)
					pc+=2
					pc+=(hi<<8)|lo
				elif keep:
					if short:
						hi=self.ram[pc]
						lo=self.ram[pc+1]
						self.push2((hi<<8)|lo,retur=retur)
						pc+=2
					else:
						self.get_stack(retur).append(self.ram[pc])
						pc+=1
			elif typ==0x01:
				if short:
					num=self.pop2(retur)
				else:
					num=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)
				if short:
					self.push2((num+1)&65535,retur=retur)
				else:
					self.get_stack(retur).append((num+1)&255)

			elif typ==0x02:
				if keep:
					continue
				
				if short:
					self.pop2(retur)
				else:
					self.get_stack(retur).pop()
			elif typ==0x03:
				if short:
					_=self.pop2(retur)
					num=self.pop2(retur)
				else:
					_=self.get_stack(retur).pop()
					num=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)
				
				if short:
					self.push2(num,retur=retur)
				else:
					self.get_stack(retur).append(num)
			elif typ==0x04:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()
								
				if keep:
					self.restore_stack(retur)
				
				
				if short:
					self.push2(a,retur=retur)
					self.push2(b,retur=retur)
				else:
					self.get_stack(retur).append(a)
					self.get_stack(retur).append(b)
			elif typ==0x05:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
					c=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()
					c=self.get_stack(retur).pop()
								
				if keep:
					self.restore_stack(retur)
				
				
				if short:
					self.push2(c,retur=retur)
					self.push2(b,retur=retur)
					self.push2(a,retur=retur)
				else:
					self.get_stack(retur).append(c)
					self.get_stack(retur).append(b)
					self.get_stack(retur).append(a)
			elif typ==0x06:
				if short:
					a=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2(a,retur=retur)
					self.push2(a,retur=retur)
				else:
					self.get_stack(retur).append(a)
					self.get_stack(retur).append(a)
			elif typ==0x07:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2(a,retur=retur)
					self.push2(b,retur=retur)
					self.push2(a,retur=retur)
				else:
					self.get_stack(retur).append(a)
					self.get_stack(retur).append(b)
					self.get_stack(retur).append(a)
			elif typ==0x08:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				self.get_stack(retur).append(1 if a==b else 0)
			elif typ==0x09:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				self.get_stack(retur).append(1 if a!=b else 0)
			elif typ==0x0a:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				self.get_stack(retur).append(1 if b>a else 0)
			elif typ==0x0b:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				self.get_stack(retur).append(1 if b<a else 0)
			elif typ==0x0c:
				if short:
					a=self.pop2(retur)
					dest=a
				else:
					a=self.get_stack(retur).pop()
					dest=pc+a
				pc=dest
				if keep:
					self.restore_stack(retur)
			elif typ==0x0d:
				con=self.get_stack(retur).pop()!=0
				if short:
					a=self.pop2(retur)
					dest=a
				else:
					a=self.get_stack(retur).pop()
					dest=pc+a
				if con:
					pc=dest
				if keep:
					self.restore_stack(retur)
			elif typ==0x0e:
				if short:
					a=self.pop2(retur)
					dest=a
				else:
					a=self.get_stack(retur).pop()
					dest=pc+a
				self.push2(pc,retur=True)
				pc=dest
				if keep:
					self.restore_stack(retur)
			elif typ==0x0f:
				if short:
					v=self.pop2(retur)
				else:
					v=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)
				
				if short:
					self.push2(v&255,v>>8,retur=not retur)
				else:
					self.get_stack(not retur).append(v)
			elif typ==0x10:
				addr=self.get_stack(retur).pop()
				
				if keep:
					self.restore_stack(retur)

				if short:
					v=self.push2((self.ram[addr+1]<<8)|self.ram[addr],retur=retur)
				else:
					v=self.get_stack(retur).append(self.ram[addr])
			elif typ==0x11:
				addr=self.get_stack(retur).pop()
				if short:
					v=self.pop2(retur=retur)
				else:
					v=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)
				
				if short:
					self.ram[addr]=v>>8
					self.ram[addr+1]=v&255
				else:
					self.ram[addr]=v&255
			elif typ==0x12:
				addr=pc+self.us8_2_s8(self.get_stack(retur).pop())
				
				if keep:
					self.restore_stack(retur)

				if short:
					v=self.push2((self.ram[addr+1]<<8)|self.ram[addr],retur=retur)
				else:
					v=self.get_stack(retur).append(self.ram[addr])
			elif typ==0x13:
				if short:
					v=self.pop2(retur=retur)
				else:
					v=self.get_stack(retur).pop()
				addr=pc+(self.get_stack(retur).pop()-128)
				
				if keep:
					self.restore_stack(retur)

				if short:
					self.ram[addr]=v>>8
					self.ram[addr+1]=v&255
				else:
					self.ram[addr]=v&255
			elif typ==0x14:
				addr=self.pop2(retur=retur)
				
				if keep:
					self.restore_stack(retur)

				if short:
					v=self.push2((self.ram[addr+1]<<8)|self.ram[addr],retur=retur)
				else:
					v=self.get_stack(retur).append(self.ram[addr])
			elif typ==0x15:
				if short:
					v=self.pop2(retur)
				else:
					v=self.get_stack(retur).pop()
				addr=self.pop2(retur=retur)


				if keep:
					self.restore_stack(retur)

				if short:
					self.ram[addr]=v>>8
					self.ram[addr+1]=v&255
				else:
					self.ram[addr]=v&255
			elif typ==0x16:
				p=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2(self.dei(p),self.dei(p+1),retur)
				else:
					self.get_stack(retur).append(self.dei(p))
						
			elif typ==0x17:
				p=self.get_stack(retur).pop()
				if short:
					v=self.pop2(retur)
					if keep:
						self.restore_stack(retur)

					self.deo(p,(v>>8)&255)
					self.deo(p+1,v&255)
				else:
					v=self.get_stack(retur).pop()

					if keep:
						self.restore_stack(retur)
					self.deo(p,v&255)
			elif typ==0x18:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2((a+b)&0xffff,retur=retur)
				else:
					self.get_stack(retur).append((a+b)&0xff)
			elif typ==0x19:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2((b-a)&0xffff,retur=retur)
				else:
					self.get_stack(retur).append((b-a)&0xff)
			elif typ==0x1a:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2((a*b)&0xffff,retur=retur)
				else:
					self.get_stack(retur).append((a*b)&0xff)
			elif typ==0x1b:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					if a==0:
						self.push2(0x0000,retur=retur)
					else:
						self.push2((a/b)&0xffff,retur=retur)
				else:
					if b==0:
						self.get_stack(retur).append(0x00)
					else:
						self.get_stack(retur).append((a/b)&0xff)
			elif typ==0x1c:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2((b&a),retur=retur)
				else:
					self.get_stack(retur).append((b&a))
			elif typ==0x1d:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2((b|a),retur=retur)
				else:
					self.get_stack(retur).append((b|a))
			elif typ==0x1e:
				if short:
					a=self.pop2(retur)
					b=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
					b=self.get_stack(retur).pop()

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2((b^a),retur=retur)
				else:
					self.get_stack(retur).append((b^a))
			elif typ==0x1f:
				if short:
					a=self.pop2(retur)
				else:
					a=self.get_stack(retur).pop()
				s=self.get_stack(retur).pop()

				rsh=s&0xf
				lsh=s>>4
				
				result=((a>>rsh)<<lsh)

				if keep:
					self.restore_stack(retur)

				if short:
					self.push2(result&0xffff,retur=retur)
				else:
					self.get_stack(retur).append(result&0xff)
			label=" "*self.symbols["maxlen"]
#			if opc in self.symbols:
#				label=self.symbols[opc]
#				label+=(" "*(self.symbols["maxlen"]-len(label)))
#			print("\t",f"{label}\t\t\t",hex(opc),f"{instr:#02x}",[f"{byt:#02x}" for byt in self.wst],[f"{byt:#02x}" for byt in self.rst])
			pc&=0xffff
		label=""
		print(self.ram[:0x10])
#		if opc in self.symbols:
#			label=self.symbols[opc]
#		print("\t",f"{label}\t",hex(opc),f"{instr:#02x}",[f"{byt:#02x}" for byt in self.wst],[f"{byt:#02x}" for byt in self.rst])
