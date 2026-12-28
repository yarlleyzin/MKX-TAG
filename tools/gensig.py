"""Gera src/native_sig.inc: 8 primeiros bytes de cada rotina nativa usada (da imagem verificada)."""
import re,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
im=open(R+'/cache/im.bin','rb').read()
rv=sorted({int(x,16) for x in re.findall(r'^NATIVE\(\w+,\s*0x([0-9A-F]+)',open(R+'/src/native.def').read(),re.M)})
open(R+'/src/native_sig.inc','w').write(''.join('{0x%X,{%s}},\n'%(r,','.join('0x%02X'%b for b in im[r:r+8])) for r in rv))
print(len(rv))
