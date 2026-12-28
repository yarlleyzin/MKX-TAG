# Le os scripts soltos do jogo (somente leitura) e lista os golpes especiais de chao que cada lutador registra.
# Uso: moves.py <pasta MKScript> [filtro]   -> saida: arquivo: nomes reais (sem o prefixo pFunc)
import sys,struct,re,os
def h(s):                                              # ScriptNameHash (FNV-1), 0xCBC520
    v=0x811c9dc5
    for c in s.encode(): v=(v*0x1000193&0xffffffff)^c
    return v
KIND={h('GenericCommand_AutoCheckAs'+k):k for k in ('GroundSpecialCommand','GroundEXSpecialCommand','SuperMoveCommand','AirSuperMoveCommand','FatalityCommand',
 'JumpingUpwardSpecialCommand','JumpingForwardSpecialCommand','JumpingBackwardSpecialCommand','AirThrowCommand')}
REG=h('FGCharacterObj_RegisterAttackCommand')
def ground(path):
    b=open(path,'rb').read(); fn={h(x.decode()):x.decode() for x in re.findall(rb'(?<=\0)pFunc\w+(?=\0)',b)}
    keys=set(fn)|set(KIND)|{REG}; w=struct.unpack('<%dI'%(len(b)//4),b[:len(b)//4*4]); ev=[x for x in w if x in keys]
    out=[]
    cur=None                                           # funcao registrada por ultimo; as marcas seguintes sao dela
    for i,x in enumerate(ev):
        if x in fn: cur=x if i+1<len(ev) and ev[i+1]==REG else None
        elif cur and KIND.get(x)=='GroundSpecialCommand': out.append(fn[cur][5:])
    return list(dict.fromkeys(out))
if __name__=='__main__':
    for f in sorted(os.listdir(sys.argv[1])):
        if f.endswith('.mko') and re.match(sys.argv[2] if len(sys.argv)>2 else '(CHAR|TRAIT)_',f): print(f[:-4]+':',' '.join(ground(os.path.join(sys.argv[1],f))))
