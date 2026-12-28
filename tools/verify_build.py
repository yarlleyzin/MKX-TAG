"""Validacao estatica do MKXTag.asi contra o PDB e o executavel (nao abre o jogo)."""
import re,os,struct,hashlib,sys
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); os.chdir(R)
import pefile
G=r'C:\Program Files (x86)\Steam\steamapps\common\MK10\Binaries\Retail\MK10.exe'
if len(sys.argv)>1: G=sys.argv[1]
bad=0
def ck(n,ok,x=''):
    global bad; bad+=not ok; print('PASS' if ok else 'FAIL',n,x)
im=open('cache/im.bin','rb').read(); d=open('src/native.def').read(); h=open('src/native.h').read()
sym={}
for l in open('cache/sym.tsv',encoding='utf-8'):
    p=l.rstrip('\n').split('\t')
    if p[1]!='P': sym.setdefault(int(p[0],16),set()).add(p[-1])
N={m[1]:(int(m[2],16),m[3]) for m in re.finditer(r'^NATIVE\((\w+),\s*0x([0-9A-F]+),.*"([^"]+)"\)$',d,re.M)}
H=[(m[1],int(m[2],16),m[3]) for m in re.finditer(r'^HOOK(?:_UI|_MENU)?\((\w+),\s*0x([0-9A-F]+),\s*(\w+)\)',d,re.M)]
w=[n for n,(r,s) in N.items() if s not in sym.get(r,())]
ck(f'{len(N)} RVAs de rotinas = PDB',not w and len(N)==94,w)
w=[n for n,s,o in H if im[s]!=(0xE9 if n in('MenuAccepted','SetGameMode') else 0xE8) or s+5+struct.unpack_from('<i',im,s+1)[0]!=N[o][0]]
ck(f'{len(H)} pontos de gancho apontam para o alvo',not w and len(H)==24,w)
ck('4 bytes de cada gancho em uma linha de cache',all((s+1)%64<=60 for _,s,_ in H))
for k,n in(('GFG','GFGGameInfo'),('GGameInfo','GGameInfo'),('GOnline','GOnline'),('GMalloc','GMalloc'),('CharList','GCharacterList')):
    ck('global '+n,n in sym.get(int(re.search(r'kRva%s = 0x([0-9A-F]+)'%k,h)[1],16),()))
ck('global FName::Names',any(l.startswith('3800518\tP') and '?Names@FName@@' in l for l in open('cache/sym.tsv',encoding='utf-8')) and 'kRvaNames = 0x3800518' in h)
def f(s):
    v=0x811C9DC5
    for c in s.encode(): v=(v*0x1000193&0xffffffff)^c
    return v
for k,s in(('PlayerEntry','PlayerEntry'),('ReEnter','TransGenericReEnterFromSide')): ck('hash '+s,int(re.search(r'kHash%s\s*= 0x(\w+)'%k,h)[1],16)==f(s))
sys.path.insert(0,'tools'); sys.argv=['x']; import tpi
def fld(t): return {n:o for o,n,_ in tpi.fields(t)}
O={k:int(v,16) for k,v in re.findall(r'\b(\w+) = (0x[0-9A-F]+)',h[h.index('namespace off'):h.index('constexpr int ')])}
for t,k,n in(('MissionInfo','MiPlayers','mPlayerCharacters'),('MissionInfo','MiEnemies','mEnemyCharacters'),('MissionInfo','MiSecretFight','mSecretFight'),('TraitDefinition',None,None)):
    F=fld(t); ck('layout '+t+' '+(n or ''),F.get(n)==O[k] if k else (F['mPackageName'],F['mCharTraitName'],F['mActivateOnCreate'],F['mTraitNumber'])==(0,16,32,36))
b=open(G,'rb').read(); ck('SHA-256 do executavel instalado',hashlib.sha256(b).hexdigest()==re.search(r'kExeSha256\[\] = "(\w+)"',h)[1])
ck('carimbo PE',struct.unpack_from('<I',b,struct.unpack_from('<I',b,60)[0]+8)[0]==0x5FA20E8D)
T=open('src/tag.cpp',encoding='utf-8').read(); E=fld('MKPROC_PRIORITY'); K=fld('MKProcStackSize')
ck('enums do processo (prioridade, pilha, camada)',(E['PRI_DEFAULT'],K['BIGSTACK_SIZE'],fld('EMoveSetDisabledType')['kMSD_GameMode'])==(0x16,3,1) and 'kPriDefault, kPidTest3, "MKXTAG_SWAP", kBigStack' in T and 'kPriDefault = 0x16, kPidTest3 = 9, kBigStack = 3' in h)
C=fld('FGCharacterObj::FGCharMutableData'); FG=fld('FG_GAME_INFO')
w=[k for k,n in dict(ChLife='mLife',ChPrevLife='mPreviousLife',ChMaxLife='mMaxLife',ChRestoreLife='mRestoreLifeValue',ChRoundsLost='mRoundsLost',ChShouldRestore='mShouldRestoreLife',ChState='mState',ChFlags='PlayerFlags',ChReacting='bAlreadyReacting').items() if 0xA28+C[n]!=O[k]]
w+=[k for k,n in dict(GfgAllowTie='bAllowTieGame',GfgTimer='mFightTimer').items() if FG[n]!=O[k]]
ck('campos de vida, KO e tempo = PDB',not w,w)
hx=lambda a,s: im[a:a+len(s)//2]==bytes.fromhex(s)
ck('pilha de RunSubMission: P1 em +68, P2 em +60, rsp fixo no CALL',hx(0x4982D2,'4889442468') and hx(0x4982E1,'4889442460') and hx(0x4982B5,'488B8868190000') and hx(0x4982C0,'488B9870190000') and hx(0x498BD6,'488B4C2460') and hx(0x498D1E,'488B4C2468') and all(k in h for k in('kFrameP1 = 0x68','kFrameP2 = 0x60')))
ck('trava nativa: letal -> mRestoreLifeValue; Brutality recusada',hx(0x1BB38B,'399FA40F0000') and hx(0x1BB3F5,'F30F10B7400A0000') and hx(0x4511E3,'E8') and 0x4511E8+struct.unpack_from('<i',im,0x4511E4)[0]==0x1DFE30)
ck('limiar nativo de morte = kDeadLine',abs(struct.unpack_from('<f',im,0x1BB37D+0x2437303)[0]-1e-4)<1e-9 and 'kDeadLine = 1e-4f' in open('src/rules.h').read())
ck('fim de partida: com matchOver so chama HandleSwapPrimaryAndBackupCharacters',hx(0x4814CD,'85D2') and 0x481681+struct.unpack_from('<i',im,0x48167D)[0]==0x48B0C0)
rel=lambda a: a+5+struct.unpack_from('<i',im,a+1)[0]
from capstone import Cs,CS_ARCH_X86,CS_MODE_64
md=Cs(CS_ARCH_X86,CS_MODE_64); dis=lambda a,n: list(md.disasm(im[a:a+n],a))
rip=lambda i: i.address+i.size+int(i.op_str.split('rip + ')[1].split(']')[0],16)
w=[i for i in dis(0x519CE0,0xE7) if 'rip + ' in i.op_str and rip(i)==0x3319FF0]
ck('heap de lutadores: contagem nativa 3 em kRvaCharBlocks',len(w)==1 and w[0].op_str.endswith(', 3') and 'kRvaCharBlocks = 0x3319FF0' in h,[i.op_str for i in w])
ck('e e lida por AllocateGameWaveHeaps',any('rip + ' in i.op_str and rip(i)==0x3319FF0 for i in dis(0x4EDAC0,0x1F7)))
SM=fld('SubMissionInfo'); ck('layout SubMissionInfo partidas exigidas',(SM['mNumPlayerMatchWinsRequired'],SM['mNumEnemyMatchWinsRequired'])==(O['SmPlayerWins'],O['SmEnemyWins']))
ck('cinematica: trilha liga 30 quadros com (1,8)',hx(0x39F951,'8D5108') and hx(0x39F954,'8D4AF9') and hx(0x39F943,'895778'))
B=fld('CharacterBucket'); GP=fld('GAMEPAD'); PI=fld('PLAYER_INFO')
ck('layout CharacterBucket',(B['mSlotID'],B['mInUse'])==(O['BuSlot'],O['BuInUse']),B)
sl=fld('SlotID'); ck('SlotID 4 e 6',(sl.get('SLOT_PLAYER3'),sl.get('SLOT_BACKUP_CHAR'))==(4,6),(sl.get('SLOT_PLAYER3'),sl.get('SLOT_BACKUP_CHAR')))
ck('layout MissionInfo indice do P2',fld('MissionInfo')['mCurrentEnemyCharacterIndex']==O['MiEnemyIndex'])
print('GAMEPAD',{k:hex(v) for k,v in GP.items() if v<0x80}); print('PLAYER_INFO.gamepad',{k:hex(v) for k,v in PI.items() if 'amepad' in k.lower()})
ck('mapa fisico: indice 11 = R3 = 0x800',struct.unpack_from('<I',im,0x271EE60+44)[0]==0x800 and im[struct.unpack_from('<Q',im,0x3141170+88)[0]-0x140000000:][:9]==bytes.fromhex('488b01ffa0c8000000'))
w=[i.op_str for i in dis(0x478350,0x200) if i.mnemonic in('mov','lea') and i.op_str.startswith('edx')]; print('ClearCharacters edx:',w)
MK=r'C:\Program Files (x86)\Steam\steamapps\common\MK10\MKScript'; ini=open('dist/MKXTag.ini',encoding='utf-8').read()
nm=re.findall(r'=((?:CHAR|TRAIT)_\w+)',ini); lo={x.lower() for x in os.listdir(MK)}
ck('8 nomes do INI existem no jogo',len(nm)==8 and all((n+'.mko').lower() in lo for n in nm),[n for n in nm if (n+'.mko').lower() not in lo])
ck('INI do pacote = fonte',open('dist/MKXTag.ini','rb').read()==open('src/MKXTag.ini','rb').read())
ck('versao 1.0.0 no binario',b'MKXTag 1.0.0 RC1' in open('dist/MKXTag.asi','rb').read())
MI=fld('MenuItem'); ME=fld('Menu'); MS=fld('MKScript'); VH=fld('ScriptVariableHeader')
ck('menu: layout MenuItem e Menu',[MI[k] for k in('mName','mAcceptCallback','mLocalize','mEnabled','mVisible','mShowNewIndicatorCats','mMenu','mMenuIndex','mInstalled')]==[0,8,12,16,20,24,32,40,44] and [ME[k] for k in('mItemTable','mNumMenuItems','mExitCallback','mParentMenu','mParentSelected','mParentSelectionIndex')]==[0,8,12,16,24,32])
ck('menu: layout MKScript e variavel',(MS['mNumStaticVariables'],MS['mStaticVariableHeaderList'],VH['data'],VH['name_hash'],VH['data_size'],VH['stride'])==(O['MsStaticCount'],O['MsStatics'],0,8,12,16))
MM=open(os.path.join(MK,'MainMenu.mko'),'rb').read(); MG=open('cache/gfx/g13.gfx','rb').read(); MC=open('src/menu.cpp',encoding='utf-8').read()
ck('menu: nomes usados existem no script do jogo',all(x.encode()+b'\0' in MM for x in('SingleFight','PlayerVPlayerOffline','GoingToSinglePlayerVersus','GoingToMultiplayerVersus','GM_MAINMENU','GM_SINGLE_VERSUS_OFF','GM_MULTI_VERSUS_OFF')) and all(struct.pack('<I',f(x)) in MM for x in('SingleFight','Versus')))
ck('menu: o filme do jogo tem quadros para ate 10 linhas',all(b'Lines%d'%i in MG for i in range(11)) and 'kMaxItems = 10' in MC)
ck('menu: o jogo tambem procura MainMenu.mko com FindScript',5+0x5F7A28+struct.unpack_from('<i',im,0x5F7A29)[0]==0xCA8B80)
HN=open('src/hud_native.cpp',encoding='utf-8').read(); AV={v:k for k,vs in sym.items() for v in vs}
vt=int([l for l in open('cache/sym.tsv',encoding='utf-8') if '??_7AS3ValueObjectInterface@GFx@Scaleform@@6B@' in l][0].split('\t')[0],16)
SL={0x10:'ObjectRelease',0x20:'GetMember',0xC0:'GetDisplayInfo',0xC8:'SetDisplayInfo',0x110:'SetText',0x120:'CreateEmptyMovieClip',0x128:'AttachMovie',0x130:'GotoAndPlay',0x138:'GotoAndPlay'}
w=[hex(o) for o,n in SL.items() if 'Scaleform::GFx::AS3ValueObjectInterface::'+n not in sym.get(struct.unpack_from('<Q',im,vt+o)[0]-0x140000000,())]
us={int(x,16) for x in re.findall(r'\bapi, (0x[0-9A-F]+)',HN)}
ck('HUD: 9 entradas da tabela AS3 = PDB, e so elas sao usadas',not w and us==set(SL),(w,[hex(x) for x in us^set(SL)]))
UF=fld('UIFightHUD'); US=fld('UIScreen'); IT=fld('MKItem')
ck('HUD: layout UIFightHUD, UIScreen, MKItem',UF['mHealthScreen']==O['UfHealthScreen'] and (US['movie'],US['ui_movie'])==(O['UsMovie'],O['UsUiMovie']),(UF['mHealthScreen'],US,IT))
FM=fld('FGFxMovie'); ck('HUD: FGFxMovie.bIsAFullyBufferedScreen',FM['bIsAFullyBufferedScreen']==O['FmBuffered'])
DI=fld('Scaleform::GFx::Value::DisplayInfo'); VL=fld('Scaleform::GFx::Value')
ck('HUD: layout DisplayInfo',[DI[k] for k in('X','Y','XScale','YScale','Alpha','VarsSet','Visible')]==[0,8,0x18,0x20,0x28,0xD4,0xD6],DI)
ck('HUD: layout Value',(VL['pObjectInterface'],VL['Type'],VL['mValue'])==(0x10,0x18,0x20),VL)
ck('HUD: fila chama impl em +18, entrada +10 (std::function)',hx(0xC5B4B6,'488B4918') and hx(0xC5B4C6,'488B01') and hx(0xC5B4CE,'48FF6010'))
GR=re.findall(r'"(_root\.[^"]*|top\.[^"]*)"',HN); ck('HUD: caminhos partem de _root, o nome que UIScreen::UIScreen da a tela',len(GR)>3 and all(x.startswith('_root.top.') for x in GR) and b'_root\0'==im[(0xC0FD46+7+struct.unpack_from('<i',im,0xC0FD49)[0]):][:6],GR)
import gfxdump; Q=gfxdump.G('cache/gfx/g7.gfx'); by={v.split('.')[-1]:k for k,v in Q.sym.items()}; pos=lambda c:{x['name']:round(x['m'][5],2) for x in Q.C[by[c]][2][0][1] if x.get('name')}
NT=[(n,float(y)) for n,y in re.findall(r'\{ "(\w+)", (-?[\d.]+), (?:0\.|kRow) \}',HN)]; PS=pos('HUDTopSide_3'); PT=pos('HUDTop_1')
ck('HUD: alturas originais = filme do jogo',len(NT)==7 and all(abs(PS[n]-y)<.02 for n,y in NT) and PT['interactLeft']==PT['interactRight']==35.5,[(n,y,PS.get(n)) for n,y in NT])
ck('HUD: filho herda o dominio de classes do pai (AddChildAt)',hx(0x1F52AC1,'488B4528') and hx(0x1F52AC5,'48894628'))
p=pefile.PE('dist/MKXTag.asi'); D=p.OPTIONAL_HEADER.DllCharacteristics
ck('PE x64 DLL',p.FILE_HEADER.Machine==0x8664 and p.is_dll())
ck('ASLR, alta entropia, DEP',D&0x160==0x160)
print('imports:',{e.dll.decode():len(e.imports) for e in p.DIRECTORY_ENTRY_IMPORT})
ck('somente DLLs do Windows',{e.dll.decode().lower() for e in p.DIRECTORY_ENTRY_IMPORT}<={'kernel32.dll','user32.dll','bcrypt.dll','gdi32.dll'})
ck('nenhuma secao RWX',not[s for s in p.sections if s.Characteristics&0xA0000000==0xA0000000])
V=fld('FD3D11Viewport'); CI=fld('MK10CharacterContentInfo'); GS=fld('GAME_STATE'); SB=fld('SWITCH_BITS')
ck('layout do viewport',(V['bOccluded'],V['SwapChain'])==(O['VpOccluded'],O['VpSwapChain']))
ck('estados de jogo e botoes',(GS['GS_PSELECT'],GS['GS_PLAY'])==(7,8) and [SB['GAMEPAD_'+x] for x in('DPAD_UP','DPAD_DOWN','DPAD_LEFT','DPAD_RIGHT','RDOWN','RRIGHT')]==[1,2,4,8,0x20,0x80])
ck('variacoes em +28 do item do elenco',hx(0x4824BB,'480344') and im[0x4824BF]==0x28 and hx(0x4824AE,'3B5C1130'),CI)
ck('PadBits lidos pelos scripts em +1C, anterior em +2C',(GP['PadBits'],GP['PrevBits'])==(O['GpButtons'],0x2C))
rel=lambda a:a+5+struct.unpack_from('<i',im,a+1)[0]
ck('troca nativa: HUD escrito em 4A07E7, personagem so em 4A0928, que apaga a variacao',rel(0x4A07E7)==0x47EC30 and rel(0x4A0928)==0x49C400 and rel(0x49C4C3)==0x54CBF0)
ck('lado do HUD: 1 para o jogador 0',hx(0x4A0737,'83FB01410F95C7') and hx(0x4A07E4,'418BCF'))
ck('variacao n em +138+28n, contador em +200',hx(0x5493C3,'4C8D9128010000') and hx(0x5493E1,'418B92D8000000') and hx(0x5493ED,'488D0C9502000000'))
# ---- assistencias
ck('processo da assistencia igual ao da troca','kPriDefault, kPidTest3, "MKXTAG_ASSIST", kBigStack' in T)
GC=fld('GenericCommand'); AC=fld('AttackCommands'); CO=fld('FGCharacterObj')
ck('layout do comando e da lista do lutador',(GC['mAutoCheckType'],GC['mFlags'],GC['CommandFunction'],CO['mAttackCommands'],AC['mCommands'],AC['mNumCommands'])==(O['CmType'],O['CmFlags'],O['CmFunction'],O['ChCommands'],0,O['AcNum']) and 'mCurrentCommand' in AC and AC['mNumCommands']==75*8)
ck('XferToSpecialMove usa a funcao em +50',hx(0x20A214,'396E50'))
ck('AmIAirborne: marca 8, estado 4605, campo 790',hx(0x1BBD00,'F681280A000008') and hx(0x1BBD0F,'81B92C0A000005460000') and 'kStAirborne = 0x4605' in h)
ck('volta ao banco: processo antigo encerrado com modo 1',hx(0x1FD56A,'83FF01') and rel(0x1FD56F)==0xCA48E0)
import moves
G_={x[:-4].lower():moves.ground(os.path.join(MK,x)) for x in os.listdir(MK) if re.match('(CHAR|TRAIT)_.*mko$',x)}
bad_=[];
for who,mv in re.findall(r'\{ "(\w+)", "([\w,]+)" \}',open('src/assist_moves.h',encoding='utf-8').read()):
    fs=[k for k in G_ if re.fullmatch('char_%s_[a-z0-9]+'%who.lower(),k)] or [k for k in G_ if k=='trait_'+who.lower()]
    if not fs: bad_.append(who)
    for x in mv.split(','): bad_+=[(k,x) for k in fs if x not in G_[k]]
ck('golpes da tabela registrados como especial de chao em todos os trajes',not bad_,bad_[:6])
import gen_icons
real=gen_icons.icons(); ic=dict(re.findall(r'ICON\("(\w+)", "([^"]+)"\)',open('src/trait_icons.inc',encoding='utf-8').read()))
ck('99 icones = scripts das variacoes',len(ic)==99 and all(real.get(k)==[v] for k,v in ic.items()))
print('sha256 asi',hashlib.sha256(open('dist/MKXTag.asi','rb').read()).hexdigest()); print('falhas:',bad); sys.exit(bad>0)
