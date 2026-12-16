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
def state_artwork(action,extras):
    if 'stateImages' not in action:
        return []
    states=action['stateImages']
    where=f"{action['id']}.stateImages"
    check(action.get('toggle') is True, f'{where} needs "toggle": true')
    if isinstance(states,list):
        check(states, f'{where} needs at least one state')
        used=set()
        paths=[]
        for index,state in enumerate(states):
            here=f'{where}[{index}]'
            check(isinstance(state,dict), f'{here} needs an object')
            number=state.get('id')
            check(type(number) in (int,float) and -1<=number<=2147483647 and number==int(number),
                  f'{here}.id needs an integer from -1 to 2147483647')
            check(number not in used, f'{where} has a duplicate id {number}')
            used.add(number)
            name=state.get('label')
            check(isinstance(name,str) and name.strip(' ') and len(name.encode())<=160 and
                  not re.search(r'[\x00-\x1f\x7f]',name), f'{here}.label needs 1-160 UTF-8 bytes of text')
            path=state.get('image')
            check(isinstance(path,str) and path.startswith('images/') and path in extras,
                  f'{here}.image needs an images/ path listed in packageFiles')
            paths.append(path)
        return paths
    check(isinstance(states,dict), f'{where} needs an array or a legacy object')
    name=states.get('label')
    check(isinstance(name,str) and 0<len(name.encode())<=80 and '\0' not in name, f'{where}.label needs 1-80 UTF-8 bytes')
    paths=[]
    for key in ('on','off','unavailable'):
        if key=='unavailable' and key not in states:
            continue
        path=states.get(key)
        check(isinstance(path,str) and path.startswith('images/') and path in extras,
              f'{where}.{key} needs an images/ path listed in packageFiles')
        paths.append(path)
    return paths
def publish(data, subdir, ext):
    name=hashlib.sha256(data).hexdigest()+ext
    (OUT/subdir/name).write_bytes(data)
    return name
def catalog_actions(actions,include_singles):
    # The host keeps linked setup commands for Edit pad and older boards.
    shared={a['connectionAction'] for a in actions if a.get('connectionAction')}
    return [label(a['name'],160) for a in actions
            if not (a.get('connectSetup') and a['id'] in shared)
            and (include_singles or not a.get('singleAction'))]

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
    required.extend(a['help'].get('image') for a in m['actions'] if isinstance(a.get('help'),dict))
    for action in m['actions']:
        required.extend(state_artwork(action,extras))
    for group in m.get('imageCategories',[]):
        label(group['name'],60)
        for item in group['images']:
            label(item['name'],120)
            required.append(item['file'])
    checked=set()
    for img in (x for x in required if x is not None):
        check(img in extras,img)
        if img not in checked:
            artwork(folder,img)
            checked.add(img)
    def gallery(name):
        return publish(artwork(folder,name),'images',Path(name).suffix.lower())
    logo=cfg.get('logo',m.get('categoryImage'))
    check(len(cfg.get('images',[]))<=8 and len(cfg.get('tags',[]))<=16,'Too many screenshots or tags')
    with tempfile.TemporaryDirectory() as temp:
        dll=Path(temp)/'StreamPadPlugin.dll'
        source(folder/'src/plugin.c',4<<20)
        extra_libs=['-lwinhttp','-lcrypt32','-lbcrypt','-lgdi32','-luser32','-lshell32','-lole32','-loleaut32'] if folder.name in {'OBSStudio','Discord','YouTube','Twitch','Kick'} else []
        subprocess.run([os.environ.get('CC','x86_64-w64-mingw32-gcc-posix'),'-std=c11','-O2','-shared','-s',
                        '-static','-Wl,--no-insert-timestamp',folder/'src/plugin.c','-o',dll.name,'-lshlwapi','-ladvapi32',*extra_libs],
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
    # ZIP compression and timestamps differ between tools. Compare the exact
    # installed bytes in manifest order, including the path and length per file.
    fingerprint=hashlib.sha256()
    for name,body in files.items():
        fingerprint.update(f'{name}\n{len(body)}\n'.encode('ascii'))
        fingerprint.update(body)
    bundle=publish(data,'packages','.zip')
    print(pid,version,len(data),bundle)
    return dict(contentSize=sum(map(len,files.values())),contentSha256=fingerprint.hexdigest(),
                id=pid,version=version,name=label(m['name'],120),author=label(m.get('author','Community'),120),
                folder=folder.name,category=label(cfg.get('category','Other'),60),
                description=label(cfg.get('description',m.get('description','')),1200),
                tags=[label(tag,40) for tag in cfg.get('tags',[])],
                logo=gallery(logo) if logo else '',images=[gallery(f) for f in cfg.get('images',[])],
                actions=catalog_actions(m['actions'],cfg.get('includeSingleActions')),size=len(data),sha256=bundle[:-4])
def catalog_layout(projects, layout):
    """Order and group by stable plugin ID. A missing layout keeps hub.json categories."""
    check(isinstance(layout,dict) and not set(layout)-{'categories','allPlugins','hiddenPlugins'},
          'Unknown layout.json setting')
    def ids(values):
        check(isinstance(values,list),'Plugin IDs must be an array')
        seen=set()
        for pid in values:
            check(token(pid) in projects, f'Unknown plugin ID in layout.json: {pid}')
            check(pid not in seen, f'Duplicate plugin ID: {pid}')
            seen.add(pid)
        return values
    hidden=set(ids(layout.get('hiddenPlugins',[])))
    pinned=ids(layout.get('allPlugins',[]))
    ranks={pid:rank for rank,pid in enumerate(pinned)}
    groups=layout.get('categories',[])
    check(isinstance(groups,list),'Expected categories array in layout.json')
    assigned,order,icons={},{},{}
    for group in groups:
        check(isinstance(group,dict) and not set(group)-{'name','icon','plugins'},'Invalid category in layout.json')
        name=label(group.get('name'),60)
        check(name.casefold() not in order, f'Duplicate category: {name}')
        order[name.casefold()]=len(order)
        icon=group.get('icon','folder')
        check(icon in ('volume','folder','system','application','hotkey','virtual','media','website',
                       'extension','timer','text','settings','phone','audioLink','brightness','sleep'),
              f'Unsupported category icon: {icon}')
        icons[name]=icon
        for index,pid in enumerate(ids(group.get('plugins',[]))):
            check(pid not in assigned, f'Plugin assigned to two categories: {pid}')
            assigned[pid]=(name,index)
    visible=[]
    for pid,folder in projects.items():
        if pid in hidden:continue
        row=plugin(folder)
        name,index=assigned.get(pid,(row['category'],len(projects)))
        row['category']=name
        row['categoryIcon']=icons.get(name,'folder')
        if pid in ranks:row['allOrder']=ranks[pid]
        visible.append(((order.get(name.casefold(),len(order)),name.casefold(),index,row['name'].casefold()),row))
    return [row for _,row in sorted(visible,key=lambda pair:pair[0])]

if __name__=='__main__':
    from check_sdk import check_source
    for path in ['packages','images']:
        (OUT/path).mkdir(parents=True,exist_ok=True)
    projects={}
    for path in sorted(ROOT.glob('*/plugin.json')):
        manifest=json.loads(source(path,65535))
        pid=token(manifest['id'])
        check_source(path.parent,manifest)
        check(pid not in projects, f'Duplicate plugin: {pid}')
        projects[pid]=path.parent
    check(0<len(projects)<=512,'Empty or oversized plugin repository')
    layout=ROOT/'layout.json'
    items=catalog_layout(projects,json.loads(source(layout,262144)) if layout.exists() else {})
    data=json.dumps(dict(schema=1,plugins=items),ensure_ascii=False,indent=2).encode()
    check(len(data)<=2<<20,'Catalog exceeds 2 MiB')
    for name in ('LICENSE.md','PLUGIN-LICENSE.md'):
        (OUT/name).write_bytes(source(ROOT/name,1<<20))
    (OUT/'index.json').write_bytes(data)
