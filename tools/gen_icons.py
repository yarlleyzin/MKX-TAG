# Gera src/trait_icons.inc: variacao -> imagem do HUD, lido dos scripts TRAIT_*.mko soltos do jogo (somente leitura).
import sys,os,re
G=sys.argv[1] if len(sys.argv)>1 else r'C:\Program Files (x86)\Steam\steamapps\common\MK10\MKScript'
P=rb'(?<=\0)(MainlineManaged/UI/[\w/]*Trait\w*/\w+)(?=\0)'
def icons():
    o={}
    for f in sorted(os.listdir(G)):
        if f.startswith('TRAIT_') and f.endswith('.mko'):
            b=open(os.path.join(G,f),'rb').read(); n=list(dict.fromkeys(re.findall(P,b)))
            if b'GetTraitHUDImage\0' in b: o[f[6:-4]]=[x.decode() for x in n]
    return o
if __name__=='__main__':
    o=icons(); amb={k:v for k,v in o.items() if len(v)!=1}; print(len(o),'variacoes; sem imagem unica:',amb)
    with open(os.path.join(os.path.dirname(__file__),'..','src','trait_icons.inc'),'w',encoding='utf-8',newline='\n') as w:
        w.write('// Gerado por tools/gen_icons.py. ICON(variacao sem TRAIT_, imagem que o script da propria variacao passa ao HUD)\n')
        for k,v in o.items():
            if len(v)==1: w.write(f'ICON("{k}", "{v[0]}")\n')
