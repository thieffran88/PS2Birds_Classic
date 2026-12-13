#!/usr/bin/env python3
"""Desmontador de bytecode Lua 5.1 do Classic (números de 32 bits, como em lua51_data.py). Só lê; não executa.
uso: lua51_disasm.py ARQUIVO.luac > SAIDA.txt   (ou importe disasm(data))"""
import struct,sys
OPS=['MOVE','LOADK','LOADBOOL','LOADNIL','GETUPVAL','GETGLOBAL','GETTABLE','SETGLOBAL','SETUPVAL','SETTABLE','NEWTABLE','SELF','ADD','SUB','MUL','DIV','MOD','POW','UNM','NOT','LEN','CONCAT','JMP','EQ','LT','LE','TEST','TESTSET','CALL','TAILCALL','RETURN','FORLOOP','FORPREP','TFORLOOP','SETLIST','CLOSE','CLOSURE','VARARG']
class R:
    def __init__(s,d):s.d=d;s.p=0
    def t(s,n):b=s.d[s.p:s.p+n];s.p+=n;return b
    def u32(s):return struct.unpack('<I',s.t(4))[0]
    def i(s):return s.u32()
    def string(s):
        n=s.u32()
        return None if n==0 else s.t(n)[:-1].decode('latin1')
def func(r):
    f={'name':r.string(),'line':r.i(),'last':r.i(),'nup':r.t(1)[0],'npar':r.t(1)[0],'va':r.t(1)[0],'stack':r.t(1)[0]}
    f['code']=[r.u32() for _ in range(r.i())]
    k=[]
    for _ in range(r.i()):
        t=r.t(1)[0]
        if t==0:k.append(None)
        elif t==1:k.append(bool(r.t(1)[0]))
        elif t==3:k.append(struct.unpack('<f',r.t(4))[0])
        elif t==4:k.append(r.string())
        else:raise ValueError('constante %d'%t)
    f['k']=k
    f['protos']=[func(r) for _ in range(r.i())]
    n=r.i();f['lines']=[r.u32() for _ in range(n)]
    for _ in range(r.i()):r.string();r.u32();r.u32()
    for _ in range(r.i()):r.string()
    return f
def fmt(v):return repr(v) if not isinstance(v,float) else ('%g'%v)
def dump(f,path,out):
    out.append('')
    out.append('== função %s (linha %s-%s, %d parâmetros, %d upvalues%s) =='%(path,f['line'],f['last'],f['npar'],f['nup'],', vararg' if f['va'] else ''))
    k=f['k']
    def K(x):return fmt(k[x]) if x<len(k) else '?'
    def RK(x):return 'K(%s)'%K(x-256) if x>=256 else 'R%d'%x
    for pc,ins in enumerate(f['code']):
        op=ins&63;a=(ins>>6)&255;c=(ins>>14)&511;b=(ins>>23)&511;bx=(ins>>14)&262143;sbx=bx-131071
        n=OPS[op] if op<len(OPS) else 'OP%d'%op
        if n=='LOADK':arg='R%d K(%s)'%(a,K(bx))
        elif n in('GETGLOBAL','SETGLOBAL'):arg='R%d _G[%s]'%(a,K(bx))
        elif n=='CLOSURE':arg='R%d proto#%d'%(a,bx)
        elif n in('GETTABLE','SELF'):arg='R%d R%d %s'%(a,b,RK(c))
        elif n=='SETTABLE':arg='R%d %s %s'%(a,RK(b),RK(c))
        elif n in('ADD','SUB','MUL','DIV','MOD','POW','EQ','LT','LE'):arg='%s %s %s'%(a,RK(b),RK(c))
        elif n=='JMP':arg='-> %d'%(pc+1+sbx)
        elif n=='CALL':arg='R%d args=%d results=%d'%(a,b-1,c-1)
        elif n=='LOADBOOL':arg='R%d %s'%(a,bool(b))
        else:arg='%d %d %d'%(a,b,c)
        out.append('  %04d [linha %d] %-10s %s'%(pc,f['lines'][pc] if pc<len(f['lines']) else 0,n,arg))
    out.append('  constantes: '+', '.join('%d=%s'%(i,fmt(x)) for i,x in enumerate(k)))
    for i,p in enumerate(f['protos']):dump(p,'%s/proto#%d'%(path,i),out)
def disasm(data):
    r=R(data);assert r.t(4)==b'\x1bLua';r.t(8)
    out=[];dump(func(r),'principal',out);return '\n'.join(out)
if __name__=='__main__':print(disasm(open(sys.argv[1],'rb').read()))
