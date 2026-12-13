#!/usr/bin/env python3
"""Catálogo dos sprites do APK do Classic (só leitura): folhas de sprites, quadros, fontes bitmap, recursos Android,
referências em scripts Lua (decodificados sem executar), biblioteca nativa e classes.dex.
uso: catalogo_sprites.py APK SAIDA.txt"""
import collections,json,re,struct,sys,zipfile
from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parent)]
from game_profiles import decode_payload
IDENT=re.compile(rb'[A-Za-z_][A-Za-z0-9_]{2,}')
def png_size(b):
    return struct.unpack('>II',b[16:24]) if b[:8]==b'\x89PNG\r\n\x1a\n' else (0,0)
def main(apk,out):
    z=zipfile.ZipFile(apk);names=z.namelist();nset=set(names)
    # 1. folhas
    sheets=[];sprites=collections.OrderedDict()
    for n in sorted(x for x in names if x.endswith('.sheet.json')):
        try:d=json.loads(decode_payload(z.read(n),'classic'))
        except Exception as e:sheets.append((n,None,None,0,str(e)));continue
        meta=d.get('meta',{});base=n[:-len('.sheet.json')];img=None
        for ext in ('png','pvr','webp','7z'):
            if base+'.'+ext in nset:img=base+'.'+ext;break
        sz=meta.get('size',{});fr=d['frames'] if isinstance(d['frames'],list) else [dict(v,filename=k) for k,v in d['frames'].items()]
        sheets.append((n,img,meta,len(fr),None))
        for f in fr:
            rec=sprites.setdefault(f['filename'],{'where':[],'dirs':set()})
            fm=f['frame'];rec['where'].append((n,img,meta.get('format'),fm['w'],fm['h'],fm['x'],fm['y'],bool(f.get('rotated')),f.get('pivot'),sz.get('scale',1)))
    # 2. recursos Android e fontes
    res=[]
    for n in names:
        if n.startswith('res/') and n.endswith('.png'):
            w,h=png_size(z.read(n));res.append((n,'PNG',w,h,'recurso Android (ícone/tela do app)'))
        elif n.startswith('assets/files/modules/') and n.endswith('.png'):
            w,h=png_size(z.read(n));res.append((n,'PNG',w,h,'módulo CloudServicesNativeSDK'))
    fonts=[n for n in names if n.startswith('assets/data/fonts/') or n.startswith('assets/fonts/')]
    # 3. referências em scripts Lua
    allnames={k.encode() for k in sprites}
    refs=collections.defaultdict(list)
    for n in names:
        if not (n.endswith('.lua') and n.startswith('assets/data/')):continue
        try:d=decode_payload(z.read(n),'classic')
        except Exception:continue
        toks=set(IDENT.findall(d))&allnames
        for t in toks:refs[t.decode()].append(n[len('assets/data/'):])
    # 4. nativo / dex
    nat={}
    for lib in [n for n in names if n.startswith('lib/') and n.endswith('.so')]:
        toks=set(IDENT.findall(z.read(lib)))&allnames;nat[lib]={t.decode() for t in toks}
    dex={t.decode() for t in set(IDENT.findall(z.read('classes.dex')))&allnames}
    # 5. saída
    L=[];A=L.append
    A('CATÁLOGO DE SPRITES - Angry Birds Classic (APK com.rovio.angrybirds.apk)')
    A('Gerado por tools/catalogo_sprites.py, somente leitura: nenhum arquivo original foi alterado.')
    A('Numeração permanente: cada sprite lógico (nome único entre todas as folhas) recebe um número; novos sprites entram no fim.')
    A('')
    A('RESUMO: %d folhas (.sheet.json), %d sprites lógicos, %d quadros físicos, %d recursos Android, %d arquivos de fonte.'%(len(sheets),len(sprites),sum(len(v['where']) for v in sprites.values()),len(res),len(fonts)))
    A('Observações: os quadros de uma mesma folha repetem-se em pastas de resolução (1024x768, base, themes_android...); cada sprite lógico lista todas as ocorrências.')
    A('Scripts Lua do APK são bytecode criptografado: foram decodificados com a chave do jogo (tools/game_profiles.py) e examinados sem execução.')
    A('')
    A('== FOLHAS ==')
    for n,img,meta,cnt,err in sheets:
        A('%s | imagem: %s | formato: %s | quadros: %d%s'%(n,img,(meta or {}).get('format','?'),cnt,' | ERRO '+err if err else ''))
    A('')
    A('== SPRITES ==')
    nums={}
    for i,(name,rec) in enumerate(sprites.items(),1):
        nums[name]=i
        w=rec['where'][0]
        A('')
        A('%d. %s'%(i,name))
        A('  dimensões: %s'%', '.join(sorted({'%dx%d'%(x[3],x[4]) for x in rec['where']})))
        A('  formato: %s'%', '.join(sorted({str(x[2]) for x in rec['where']})))
        A('  localização: '+'; '.join('%s [%d,%d%s]'%(x[0],x[5],x[6],' girado' if x[7] else '') for x in rec['where'][:6])+('; +%d ocorrências'%(len(rec['where'])-6) if len(rec['where'])>6 else ''))
        m=re.match(r'^(.*?)[_ ]?(\d+)$',name)
        sib=[k for k in sprites if m and k!=name and re.match(r'^'+re.escape(m.group(1))+r'[_ ]?\d+$',k)]
        if sib:A('  animação/série: %d quadros com o prefixo "%s" (ex.: %s)'%(len(sib)+1,m.group(1),', '.join(sib[:4])))
        r=refs.get(name,[])
        if r:A('  scripts: %d arquivo(s): %s'%(len(r),', '.join(r[:8])+(', ...' if len(r)>8 else '')))
        else:A('  scripts: nenhuma referência por nome nos scripts Lua do APK')
        libs=[l for l,s in nat.items() if name in s]
        if libs:A('  biblioteca nativa: '+', '.join(libs))
        if name in dex:A('  classes.dex: citado')
    A('')
    A('== RECURSOS ANDROID E MÓDULOS (PNG) ==')
    for k,(n,f,w,h,d) in enumerate(res,len(sprites)+1):
        A('%d. %s | %s | %dx%d | %s'%(k,n,f,w,h,d))
    A('')
    A('== FONTES ==')
    for n in fonts:A('- %s | %d bytes'%(n,z.getinfo(n).file_size))
    Path(out).write_text('\n'.join(L)+'\n',encoding='utf-8')
    print(len(sprites),'sprites',len(res),'recursos')
if __name__=='__main__':main(sys.argv[1],sys.argv[2])
