"""Compile reviewed sources without running plugin scripts or binaries."""
from pathlib import Path
import hashlib, io, json, os, re, subprocess, sys, tempfile, zipfile
ROOT = Path(__file__).resolve().parents[1]
OUT = Path(sys.argv[1] if len(sys.argv)>1 else ROOT/'dist').resolve()
def check(value, reason):
    if not value:
        raise ValueError(reason)
def label(value, maximum):
    check(isinstance(value,str) and 0<len(value.strip())<=maximum and '\0' not in value, 'Invalid text')
    return value.strip()
def source(file, limit):
    check(file.resolve().is_relative_to(ROOT) and not file.is_symlink() and 0<file.stat().st_size<=limit, str(file))
    return file.read_bytes()
def leaf(s):
    check(re.fullmatch(r'[a-zA-Z0-9_-][a-zA-Z0-9_. -]{0,109}',s) and not s.endswith((' ','.')) and
          not re.fullmatch(r'con|prn|aux|nul|(?:com|lpt)\d',s.split('.')[0].rstrip(' ').lower()),s)
    return s
IMAGE_TYPES={'.png','.gif','.webp','.jpg','.jpeg'}
def package_path(s):
    check(isinstance(s,str) and s.lower()!='images',s)
    if s.startswith('images/'):
        leaf(s[7:])
        check(Path(s).suffix.lower() in IMAGE_TYPES,s)
    else:
        leaf(s)
        check(Path(s).suffix.lower() not in IMAGE_TYPES,'Use images/'+s+' for plugin artwork')
    return s
def token(s):
    check(re.fullmatch('[a-z0-9._-]{1,64}',s) and '..' not in s and not s.startswith('.'),s)
    return s
def artwork(folder, name):
    check(package_path(name).startswith('images/'),name)
    check(not (folder/'images').is_symlink(),'The images directory must be local')
    data=source(folder/name,12<<20)
    suffix=Path(name).suffix.lower()
    check((suffix=='.png' and data.startswith(b'\x89PNG\r\n\x1a\n')) or
          (suffix=='.gif' and data[:6] in (b'GIF87a',b'GIF89a')) or
          (suffix in ('.jpg','.jpeg') and data.startswith(b'\xff\xd8\xff')) or
          (suffix=='.webp' and data[:4]==b'RIFF' and data[8:12]==b'WEBP'), name)
    return data
def publish(data, subdir, ext):
    name=hashlib.sha256(data).hexdigest()+ext
    (OUT/subdir/name).write_bytes(data)
    return name
def plugin(folder):
    check(re.fullmatch(r'[A-Za-z0-9_-][A-Za-z0-9_.-]{0,79}',folder.name),folder.name)
    raw=source(folder/'plugin.json',65535)
    m=json.loads(raw)
    cfg=json.loads(source(folder/'hub.json',65535)) if (folder/'hub.json').exists() else {}
    pid=token(m['id'])
    version=m['version']
    check(re.fullmatch(r'[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}',version) and max(map(int,version.split('.')))<=65535,version)
    check(m['abi']==1 and 0<len(m['actions'])<=96 and
          len({token(a['id']) for a in m['actions']})==len(m['actions']),pid)
    check(all(type(m.get(i,False)) is bool for i in ('restartOnInstall','restartOnUpdate')),pid)
    extras=m.get('packageFiles',[])
    check(isinstance(extras,list),'Invalid packageFiles')
    names=['plugin.json','StreamPadPlugin.dll',*extras]
    check(len(names)<=64 and len({package_path(s).lower() for s in names})==len(names),names)
    required=[m.get('categoryImage')]+[a.get('image') for a in m['actions']]
    for group in m.get('imageCategories',[]):
        label(group['name'],60)
        for item in group['images']:
            label(item['name'],120)
            required.append(item['file'])
    for img in (x for x in required if x is not None):
        check(img in extras,img)
        artwork(folder,img)
    def gallery(name):
        return publish(artwork(folder,name),'images',Path(name).suffix.lower())
    logo=cfg.get('logo',m.get('categoryImage'))
    check(len(cfg.get('images',[]))<=8 and len(cfg.get('tags',[]))<=16,'Too many screenshots or tags')
    with tempfile.TemporaryDirectory() as temp:
        dll=Path(temp)/'StreamPadPlugin.dll'
        source(folder/'src/plugin.c',4<<20)
        subprocess.run([os.environ.get('CC','x86_64-w64-mingw32-gcc-posix'),'-std=c11','-O2','-shared','-s',
                        '-static','-Wl,--no-insert-timestamp',folder/'src/plugin.c','-o',dll.name,'-lshlwapi','-ladvapi32'],
                       cwd=temp,check=True,timeout=180)
        exports=subprocess.check_output(['x86_64-w64-mingw32-objdump','-p',dll],timeout=30)
        check(b'pei-x86-64' in exports and re.search(rb'\sStreamPadPlugin\s*$',exports,re.M),'Missing x64 StreamPadPlugin export')
        files={'plugin.json':raw,'StreamPadPlugin.dll':dll.read_bytes()}
        for name in extras:
            doc=folder/name
            if name.startswith('images/'):
                files[name]=artwork(folder,name)
            else:
                # Legacy plugins may keep their non-image extras in assets/.
                files[name]=source(doc if doc.is_file() else folder/'assets'/name,32<<20)
            check(sum(map(len,files.values()))<=64<<20,'Too much uncompressed data')
        stream=io.BytesIO()
        with zipfile.ZipFile(stream,'w') as package:
            for name,data in files.items():
                package.writestr(zipfile.ZipInfo(name),data,compress_type=zipfile.ZIP_DEFLATED)
    data=stream.getvalue()
    check(len(data)<=32<<20,'Package exceeds 32 MiB')
    bundle=publish(data,'packages','.zip')
    print(pid,version,len(data),bundle)
    return dict(id=pid,version=version,name=label(m['name'],120),author=label(m.get('author','Community'),120),
                folder=folder.name,category=label(cfg.get('category','Other'),60),
                description=label(cfg.get('description',m.get('description','')),1200),
                tags=[label(tag,40) for tag in cfg.get('tags',[])],
                logo=gallery(logo) if logo else '',images=[gallery(f) for f in cfg.get('images',[])],
                actions=[label(a['name'],160) for a in m['actions']],size=len(data),sha256=bundle[:-4])
if __name__=='__main__':
    for path in ['packages','images']:
        (OUT/path).mkdir(parents=True,exist_ok=True)
    items=[plugin(path.parent) for path in sorted(ROOT.glob('*/plugin.json'))]
    check(0<len(items)<=512 and len({p['id'] for p in items})==len(items),'Empty, duplicate or oversized catalog')
    data=json.dumps(dict(schema=1,plugins=items),ensure_ascii=False,indent=2).encode()
    check(len(data)<=2<<20,'Catalog exceeds 2 MiB')
    for name in ('LICENSE.md','PLUGIN-LICENSE.md'):
        (OUT/name).write_bytes(source(ROOT/name,1<<20))
    (OUT/'index.json').write_bytes(data)
