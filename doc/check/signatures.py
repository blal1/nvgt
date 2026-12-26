"""usage: signatures.py ROOT PREDEFINED [-v] [--scope substring]
Strict check of doc/src/references/builtin against the registered core API (an as.predefined dump).
MISSING   a registered class, member, overload, enum value, global function, variable or funcdef that has no signature (enum value: mention) in the place where it belongs
MISMATCH  a documented signature whose name exists there, but not with these types, parameter names, defaults or const
GHOST     a documented signature whose name isn't registered there at all
ARGS      an argument of the signatures without a description, or a description that doesn't match them
FILE      a page docgen.py doesn't read
Members may be documented by a base class or shared page (see BASES and SHARED)."""
import sys,os,re,io,collections
root,pre=sys.argv[1:3]; base=os.path.join(root,'doc','src','references','builtin')
scope=sys.argv[sys.argv.index('--scope')+1] if '--scope' in sys.argv else ''
ATOM='atomic_(int|uint|int8|uint8|int16|uint16|int32|uint32|int64|uint64|bool|signed_lock_free|unsigned_lock_free|float|double)$'
STREAMS=r'(file|(hex|base32|base64)_(en|de)coder|random_reader|discarding_writer|(duplicating|deflating|inflating|counting|line_converting|memory)_(reader|writer)|asset_(en|de)cryptor)$'
# class regex -> pages of these classes also document its members
BASES=[(STREAMS,['datastream']),(r'audio_(node_chain|.*_node|.*_filter|engine|.*encoder|data_source|decoder|ring_buffer)$|mixer$|sound$|reverb3d$|microphone$|tone_synth$',['audio_node']),('sound$',['mixer']),(r'audio_(decoder|ring_buffer)$|microphone$',['audio_data_source']),(r'audio_(wav|opus)_encoder$',['audio_encoder']),('microphone$',['audio_ring_buffer']),
(r'physics_\w+_shape$',['physics_shape','physics_convex_shape']),(r'http_re\w+$|mail_message$',['internet_message_header','name_value_collection']),('internet_message_header$',['name_value_collection']),('https_client$',['http_client']),('stream_socket$|web_socket$',['socket']),('web_socket$',['stream_socket']),(r'random_(generator|pcg|well|gamerand|xorshift)$',['random_interface']),(r'const_weakref$',['weakref']),(r'dictionaryvalue$',['dictionary']),
(r'(fast_|named_|spinlock_)mutex$',['mutex']),(ATOM,['atomic_t']),(r'engine_\w+_event$',['engine_event','events']),('dictionaryiter$',['dictionary'])]
AUTO={'opImplCast','opCast'}  # handle casts between a class and its bases, described by the class pages
def rd(p): return io.open(p,encoding='utf-8-sig',errors='replace').read().replace('\r\n','\n')
def split(s):
    out=[];d=0;c='';q=''
    for ch in s:
        if q: c+=ch; q='' if ch==q else q; continue
        if ch in '"\'': q=ch
        if ch in '(<[{': d+=1
        if ch in ')>]}': d-=1
        if ch==',' and d==0: out.append(c); c=''
        else: c+=ch
    if c.strip(): out.append(c)
    return out
ENUMV={}
def nt(t):
    t=re.sub(r'\s+',' ',t).strip(); t=re.sub(r'\s*([&@<>\[\],+])\s*',r'\1',t)
    t=re.sub(r'\barray<([^<>]*)>',r'\1[]',t); t=re.sub(r'\bint32\b','int',t); t=re.sub(r'\buint32\b','uint',t); t=re.sub(r'(\b\w+|\[\])::(?=\w)',lambda m:'' if m.group(1)!='[]' else '\0',t); t=re.sub(r'\w+\0','',t)
    t=t.replace('@+','@'); t=re.sub(r'&(?!in|out)','&inout',t)
    return t
def nd(d):
    if d is None: return None
    d=re.sub(r'\s+','',d); d=re.sub(r'\w+::','',d)
    d=str(ENUMV.get(d,d)); d='""' if d=="''" else d
    if re.match(r'^[-\d.]+f?$',d): d='%g'%float(d.rstrip('f').rstrip('.') or 0)
    return d
Sig=collections.namedtuple('Sig','name ret params const raw')
def parse(l):
    """Declaration -> Sig; params None for a variable or property. Param: (type,name,default)"""
    raw=l=l.strip().rstrip(';').strip(); l=re.sub(r'\b(final|override|explicit|property|shared|funcdef)\b\s*','',l).strip()
    ro=bool(re.search(r'\{\s*get(\s+const)?\s*;?\s*\}',l)); l=re.sub(r'\s*\{[^}]*\}\s*$','',l)
    l=re.sub(r'^(async|array|grid|weakref|const_weakref|memory_buffer)<T>\(',r'\1(',l); l=re.sub(r'^T\[\]\(','array(',l)
    m=re.match(r'^(.*?)([~\w]+)\s*\((.*)\)\s*(const)?$',l,re.S) if '(' in l.split('=')[0] else None
    if m and m.group(2) not in('in','out','inout'):
        ret=re.sub(r'\w+(<\w+>)?::$|^\w+<\w+>$','',m.group(1).strip()) if not l.startswith('async<T>(') else ''; ps=[]
        for p in split(m.group(3)):
            p=p.strip(); df=None
            if p in('void',''): continue
            k=re.match(r'^(.*?[^=!<>])=(?!=)(.*)$',p,re.S)
            if k: p,df=k.group(1).strip(),k.group(2).strip()
            k=re.match(r'^(.*?(?:&\s*(?:inout|in|out)?|[\s@\]>+]))\s*(\w+)$',p,re.S)
            if k and k.group(1).strip() not in('const','') and not(k.group(2) in('in','out','inout') and k.group(1).rstrip().endswith('&')): t,n=k.group(1),k.group(2)
            else: t,n=p,''
            ps.append((nt(t),n,nd(df)))
        return Sig(m.group(2),nt(ret),tuple(ps),bool(m.group(4)),raw)
    m=re.match(r'^(const\s+)?([\w:<>\[\]@&, ]+?[\s@&\]>])\s*(?:\w+(?:<\w+>)?::)?(\w+)(?:\s*=\s*[\w-]+)?$',l)
    if not m or m.group(2).strip().split(' ')[0] in('return','namespace','class','enum','typedef','else'): return None
    return Sig(m.group(3),nt(m.group(2)).replace('&inout','&'),None,ro or bool(m.group(1)),raw)
# registered
for m in re.finditer(r'^\t(\w+) = (-?\d+),?$',rd(pre),re.M): ENUMV[m.group(1)]=m.group(2)
classes=collections.OrderedDict(); enums=collections.OrderedDict(); gf=collections.OrderedDict(); gv=collections.OrderedDict(); fd=collections.OrderedDict()
cur=None; NS={}; inns=''
for l in rd(pre).split('\n'):
    s=l.strip()
    if not s or s.startswith('//'): continue
    m=re.match(r'namespace [\w:]+ \{ (.*;) \}$',s)
    if m: s=m.group(1)
    elif s.startswith('namespace'): inns=re.match(r'namespace (\w+)',s).group(1)+'::'; continue
    m=re.match(r'(class|interface|enum) (\w+)',s)
    if m and s.endswith('{'): cur=(m.group(1),m.group(2)); NS[m.group(2)]=inns; (enums if m.group(1)=='enum' else classes).setdefault(m.group(2),[]); continue
    if m and s.startswith('class'): pass
    if s.startswith('}'):
        if cur is None: inns=''
        cur=None; continue
    if cur and cur[0]=='enum': enums[cur[1]].append(re.match(r'\w+',s).group(0)); continue
    if s.startswith('typedef'): continue
    g=parse(s)
    if not g: print('UNPARSED',s); continue
    if g.name.startswith('~'): continue
    if g.name==(cur and cur[1]) and g.params and g.params[0][0]=='int&in' and g.params[0][1] in('','type','subtype'): g=g._replace(params=g.params[1:])  # hidden type argument of templates
    if cur: classes[cur[1]].append(g)
    elif s.startswith('funcdef'): fd.setdefault(g.name,[]).append(g)
    else: (gv if g.params is None else gf).setdefault(g.name,[]).append(g)
low={c.lower():c for c in classes}
# accessors registered without the property keyword are plain methods: ask the compiler which of them work as properties
import subprocess
def probe():
    src=[]; key=[]
    def add(k,l): key.append(k); src.append(l)
    for c,ms in list(classes.items())+[(None,[x for v in gf.values() for x in v])]:
        ty={'array':'int[]','grid':'grid<int>','weakref':'weakref<datastream>','const_weakref':'const_weakref<datastream>','async':'async<int>','memory_buffer':'memory_buffer<int>'}.get(c,c); ty=NS.get(c,'')+ty if c else ty
        for g in ms:
            k=re.match(r'(get|set)_(\w+)$',g.name)
            if not k or k.group(2)=='opIndex' or len(g.params or ())!=(k.group(1)=='set'): continue
            o='o.' if c else ''; a=ty+'&inout o' if c else ''; n=len(src)
            add((c,g.name),'void f%d(%s) { %s%s; }'%(n,a,o,k.group(2)) if k.group(1)=='get' else 'void f%d(%s) { %s%s = %sget_%s(); }'%(n,a,o,k.group(2),o,k.group(2)) if any(x.name=='get_'+k.group(2) for x in ms) else 'void f%d(%s) { %s v; %s%s = v; }'%(n,a,re.sub('^const |&.*','',g.params[0][0]),o,k.group(2)))
    f=os.path.join(os.path.dirname(pre),'accessors.nvgt'); io.open(f,'w',encoding='utf-8',newline='\n').write('\n'.join(src)+'\nvoid main() {}\n')
    t=subprocess.run([os.path.join(root,'release','nvgt.exe'),'-c',f],capture_output=True,text=True,errors='replace',timeout=100); t=t.stdout+t.stderr
    r=set()
    for m in re.finditer(r'line: (\d+) \(\d+\)\s*\nERROR: (.*)',t):
        i=int(m.group(1))-1
        if i<len(key) and re.search(r'is not a member|no set accessor|No matching symbol|no get accessor|read-only',m.group(2)): r.add(key[i])
        elif i<len(key) and '-v' in sys.argv: print('PROBE',key[i],m.group(2))
    return r
PLAIN=probe()
# documented
pages={}
for dp,_,fn in os.walk(base):
    for f in fn:
        if f.lower().endswith(('.md','.nvgt')): p=os.path.join(dp,f); pages[os.path.relpath(p,base).replace('\\','/')]=rd(p)
def prose(rel,t):
    if rel.endswith('.nvgt'): m=re.match(r'\s*/\*\*(.*?)\*/',t,re.S); t=m.group(1) if m else ''
    t=re.sub(r'^\s*#+ *Examples?\b.*?(?=^\s*#+ |\Z)','',t,flags=re.S|re.M|re.I) if not rel.endswith('.nvgt') else t
    return t
def sigs(rel,t):
    out=[]; md=rel.endswith('.md'); fence=False; zone=True; plist='properties' in os.path.basename(rel).lower()
    t=re.sub(r'^\s*```\w*\n(.*?)^\s*```',lambda m: m.group(0) if all(re.search(r'[;}]\s*(//.*)?$',x) for x in m.group(1).split('\n') if x.strip()) and '\t}' not in m.group(1) and not re.search(r'^\s*[\w@<>\[\]]+ \w+( = [^()]*(;|\w\()|;\s*$)',m.group(1),re.M) else '',t,flags=re.S|re.M)
    for l in prose(rel,t).split('\n'):
        s=l.strip().replace('\\<','<').replace('\\>','>')
        if s.startswith('##'): plist='properties' in s.lower()
        if s.startswith('##') and not s.startswith('###') and not re.match(r'#+ (function|method|propert|constructor|operator|signature|listener)',s,re.I): zone=False
        k=re.match(r'^\*\s+(`?)([\w<>\[\]@ ]+?[\s@]\w+)\1:',s)
        if k and plist:
            g=parse(k.group(2)+';')
            if g: out.append(g if k.group(1) else g._replace(const=None))
            continue
        if s.startswith('```'): fence=not fence; continue
        k=re.match(r'^(?:\d+\.\s+|[*-]\s+|#+\s*)?`+([^`]+[;}])`+',s)
        if k: s=k.group(1)
        elif md and not fence or not md and not zone: continue
        else: s=re.sub(r'^(\d+\.|\*)\s+','',s)
        if not re.search(r'[;}]$',s) or not re.match(r'^[~\w]',s) or re.match(r'^(return|if|for|while|[\w.]+\s*(=|\(\s*\w*\.))',s): continue
        if re.match(r'^[\w<>\[\]]+@? \w+ = \w+;',s) and not s.startswith('const') and own[rel]: continue
        s=re.sub(r'\s*//.*$','',s); g=parse(s)
        if g and g.params is not None and not g.ret and g.name.lower() not in low|{'atomic_t':0}: continue
        if g and g.params is not None and '.' in g.raw.split('(')[0]: continue
        if g and g.params and any(re.match(r'^my_\w+$',x[0]) for x in g.params): continue
        if g and re.search(r'\w\(',g.raw) and g.params and any(x[0]=='' or re.match(r'^[\d"]',x[0]) for x in g.params): continue
        if g and not(g.params is None and ' ' in g.ret.replace('const ','')): out.append(g)
    return out
doc={}; own={}   # doc[class lower]= list of (sig,page); own[page]=class or None
for rel,t in pages.items():
    parts=[re.sub(r'^[!_-]+|\.\w+$','',x).lower().rstrip('@+') for x in rel.split('/')]; c=None
    for x in parts[1:-1]+([] if len(parts)>1 and parts[-2] in('properties','methods','operators') else parts[-1:]):
        x=x.replace('atomic_t','atomic_t')
        if x in low or x in('atomic_t','engine_event') : c=x if not c or parts.index(x)<=len(parts)-1 else c
    if 'functions' in parts[1:3] or 'global properties' in parts or 'constants' in parts or 'funcdefs' in parts or 'enums' in parts: c=None
    own[rel]=c
    for g in sigs(rel,t):
        q=re.search(r'\b(\w+)(?:<\w+>)?::~?\w+\s*(\(|;|$|\{)',g.raw.split('(')[0]+('(' if '(' in g.raw else ';'))
        cc=q.group(1).lower() if q and q.group(1).lower() in low else c
        doc.setdefault(cc,[]).append((g,rel))
text=collections.defaultdict(str)
for rel,t in pages.items(): text[own[rel]]+='\n'+re.sub(r'\W',' ',os.path.basename(rel))+'\n'+prose(rel,t)
out=[]
def rep(kind,where,msg,page=''): 
    if scope in (page or where): out.append((kind,where,msg,page))
def chain(c):
    r=[c.lower()]
    for rx,b in BASES:
        if re.match(rx,c.lower()): r+=b
    return r
def ren(g,b,c):
    """methods of a base return the derived class when chained"""
    return g if b==c.lower() or not g.ret.endswith('&') else g._replace(ret=re.sub(r'\b%s\b'%b,c,g.ret,flags=re.I))
def subst(g,c,T):
    f=lambda t: re.sub(r'\bT\b',T,t)
    return g._replace(ret=nt(f(g.ret)),params=None if g.params is None else tuple((nt(f(a)),b,d) for a,b,d in g.params))
def same(a,b,names=True):
    """documented a against registered b"""
    if (a.params is None)!=(b.params is None): return False
    if a.params is None: return pte(a.ret,b.ret) and cq(a,not b.const)
    if a.const!=b.const or not eq(a.ret,b.ret) and not a.name in classes: return False
    ap,bp=a.params,b.params
    if ap and ap[-1][0].endswith('...'):   # documented as variadic
        ap=ap[:-1]+tuple(ap[-1:]*0); bp=bp[:len(ap)]; ap=ap[:max(len(bp),1)]
    return len(ap)==len(bp) and all((eq(x[0],y[0]) or x[0]=='...') and (not y[1] or x[1]==y[1]) and x[2]==y[2] for x,y in zip(ap,bp))
def eq(d,r):
    d,r=(x if re.search('[&@]',x) else re.sub('^const ','',x) for x in(d,r))  # const on a value is the implementation's business
    if d==r: return True
    # T, G and listener are the placeholders of family pages
    return bool(re.search(r'\b(T|G|listener)\b',d)) and re.fullmatch(re.sub(r'\b(T|G|listener)\b',r'[\\w<>\\[\\]]+',re.escape(d).replace(r'\ ',' ')),r) is not None
def props(ms,c=None):
    """property view of accessors"""
    r=collections.OrderedDict()
    for g in ms:
        if g.params is None: r.setdefault(g.name,[g.ret,not g.const,None]); continue
        k=re.match(r'(get|set)_(\w+)$',g.name)
        if not k or (c,g.name) in PLAIN: continue
        if k.group(1)=='get' and len(g.params)==0: e=r.setdefault(k.group(2),[None,False,None]); e[0]=g.ret
        elif k.group(1)=='set' and len(g.params)==1 and g.ret=='void':  # only void setters are property accessors
            e=r.setdefault(k.group(2),[None,False,None]); e[1]=True; e[2]=g.params[0][0]
    return r
def tparam(c):
    m=re.match(ATOM,c)
    if m: return {'signed_lock_free':'int64','unsigned_lock_free':'uint64'}.get(m.group(1),m.group(1))
    return 'T'
def cq(d,writable):
    """a property list may leave const to its introduction (None); a handle needs no const to be read-only"""
    return d.const is None or (not d.const)==writable or not writable and re.search('[@&]',d.ret) is not None
def pte(a,b):
    """vectors and the like are returned as handles to copies and documented as values"""
    a,b=pt(a),pt(b); return a==b or b in(a+'@',a+'&') and a in('vector','quaternion','plane','string','thread_pool')
def pt(t): return re.sub(r'^(const )+|&(in|out|inout)?$','',t or '').strip()
used=set()
snip=collections.defaultdict(list)
for rel,t in pages.items():
    for m in re.finditer(r'`+([^`\n]*\w\([^`\n]*\)[^`\n]*)`+|^\s*>? ?(\w[\w@&<> ]* \w+\(.*\);?)\s*$',prose(rel,t),re.M):
        g=parse((m.group(1) or m.group(2)))
        if g: snip[g.name].append((g,rel)); snip[''].append((g,rel))
def inline(g,c):
    """signature given in backticks in the text of a page that names the class"""
    return any(same(d,g) and re.search(r'\b%s\b'%c,pages[p]) for d,p in snip[g.name])
def check(where,reg,cands,T,cname,strictbase):
    """cands: [(sig,page,isown)]"""
    pr=props(reg,cname); by=collections.defaultdict(list)
    for g,p,o in cands:
        by[cname if g.name=='atomic_T' else g.name].append((subst(g,cname,T)._replace(name=cname) if g.name=='atomic_T' else subst(g,cname,T),p,o,g))
    for g in reg:
        k=re.match(r'(get|set)_(\w+)$',g.name); pn=k.group(2) if k else None
        ds=by.get(g.name,[])
        if g.name in AUTO:
            for d,p,o,orig in ds:
                if same(d,g): used.add((orig.raw,p,cname))
            continue
        if g.name in('get_opIndex','set_opIndex') and by.get('opIndex'): 
            for d,p,o,orig in by['opIndex']: used.add((orig.raw,p,cname))
            continue
        ok=False
        for d,p,o,orig in ds:
            if same(d,g) or (not o and d.params is not None and g.params is not None and len(d.params)==len(g.params) and all(eq(x[0],y[0]) for x,y in zip(d.params,g.params))): ok=True; used.add((orig.raw,p,cname))
        if pn and pn in pr:
            for d,p,o,orig in by.get(pn,[]):
                if d.params is None:
                    t,w,st=pr[pn]; ok=True
                    if pte(d.ret,t or st) and cq(d,w): used.add((orig.raw,p,cname))
                    elif not o: used.add((orig.raw,p,cname))
        # open() of a stream takes the arguments of its constructor, see datastream::open
        if not ok and g.name=='open' and re.match(STREAMS+'|datastream$',cname): ok=any(same(d._replace(name='open',ret='bool'),g) for d,*_ in by.get(cname,[]))
        if not ok: ok=inline(g,cname)
        if not ok: rep('MISSING',where,g.raw)
for c,ms in classes.items():
    ch=chain(c); cands=[(ren(g,b,c),p,b==ch[0] or b=='atomic_t') for b in ch for g,p in doc.get(b,[])]
    if not any(own[p]==b or c.lower()==re.sub(r'\W','',os.path.splitext(os.path.basename(p))[0]).lower() for p in pages for b in ch if b==ch[0] or b=='atomic_t') and not any(re.search(r'(interface|class) %s\b'%c,t) for t in pages.values()): rep('MISSING',c,'(class has no page)')
    check(c,ms,cands,tparam(c),c,True)
allreg=[x for v in gf.values() for x in v]; allv=[x for v in gv.values() for x in v]
gl=[(g,p,True) for g,p in doc.get(None,[])]
gby=collections.defaultdict(list)
for g,p,_ in gl: gby[g.name].append((g,p))
for n,v in list(gf.items())+list(gv.items())+list(fd.items()):
    pn=re.sub(r'^(get|set)_','',n)
    for g in v:
        ok=False
        for d,p in gby.get(n,[])+[(d,p) for k in doc if k for d,p in doc[k] if d.name==n and (n in fd or n in gf)]:  # some are shown with the class they create
            if same(d,g): ok=True; used.add((d.raw,p,None))
        if pn!=n:
            was=ok
            for d,p in gby.get(pn,[]):
                if d.params is None:
                    t,w,st=props(v+gf.get(('set_' if n.startswith('get') else 'get_')+pn,[])).get(pn,(None,None,None)); ok=True
                    if t is None and st is None: ok=was; continue
                    if pte(d.ret,t or st) and cq(d,w): used.add((d.raw,p,None))
        if not ok and g.params is None: ok=any(own[p] is None and re.search(r'^\s*[*-] .*\b%s\b|^#+ .*\b%s\b'%(n,n),prose(p,pages[p]),re.M) for p in pages if '/Constants/' in p or 'Global Prop' in p)
        if not ok and n in fd: ok=any(re.search(r'\b%s\b'%n,pages[p]) and d.params is not None and same(d._replace(name=n,ret=g.ret,params=tuple((a,b,None) for a,b,_ in d.params)),g._replace(params=tuple((a,b,None) for a,b,_ in g.params))) for d,p in snip[''])
        if not ok: rep('MISSING','global',g.raw)
for e,vs in enums.items():
    pg=[p for p in pages if re.sub(r'^\W+|\.\w+$','',p.split('/')[-1]).lower()==e.lower()] or [p for p in pages if re.search(r'\b%s\b'%e,prose(p,pages[p])) and ('enum' in p.lower() or 'constant' in p.lower())]
    key=os.path.join(root,'doc','src','appendix','Key Codes and Constants.md')
    t='\n'.join(pages[p] for p in pg)
    if e in('key_code','key_modifier'): t+=rd(key)
    if not pg and e not in t: rep('MISSING',e,'(enum has no page)')
    w=set(re.findall(r'\w+',t))
    for x in vs:
        if x not in w: rep('MISSING',e,x)
    if pg and e not in('key_code','key_modifier'):
        for p in pg:
            for x in re.findall(r'^\s*[*-]\s+`?([A-Z][A-Z0-9_]{3,})\b`?',prose(p,pages[p]),re.M):
                if x not in vs and x not in gv and not any(x in o for o in enums.values()): rep('GHOST',e,x,p)
# documented signatures that nothing registered consumed
names=set(gf)|set(gv)|set(fd); usedset={(r,p) for r,p,_ in used}; gp=props(allreg)
for c,l in doc.items():
    for g,p in l:
        if (g.raw,p) in usedset or '{{' in g.raw or 'listener@ listener' in g.raw and '/Events/' in p: continue
        if g.name=='callback' and '/Events/' in p and any(same(g._replace(name=k,ret='void'),x._replace(ret='void')) for k,v in fd.items() for x in v): continue
        if c and any(same(g,x) for x in gf.get(g.name,[])): continue  # a function described with the class it creates
        if g.name in classes and c is None: c2=g.name.lower()
        else: c2=c
        if c2 is None:
            kn=g.name in names or g.name in gp
            reg=[x.raw for k in(g.name,'get_'+g.name,'set_'+g.name) for x in gf.get(k,[])+gv.get(k,[])+fd.get(k,[])]; rep('MISMATCH' if kn else 'GHOST','global',g.raw+('  << '+' ; '.join(reg[:3])[:160] if reg else ''),p)
        else:
            cl=[k for k in classes if c2 in chain(k)]; kn=any(g.name==m.name or g.name in props(classes[k],k) or m.name in ('get_'+g.name,'set_'+g.name) for k in cl for m in classes[k])
            reg=[x.raw for k in cl[:1] for x in classes[k] if x.name in(g.name,'get_'+g.name,'set_'+g.name)]; rep('MISMATCH' if kn else 'GHOST',c2,g.raw+('  << '+' ; '.join(reg[:3])[:160] if reg else ''),p)
for rel,t in pages.items():
    ss=[g for g in sigs(rel,t) if g.params is not None]; body=prose(rel,t)
    sec=re.findall(r'^\s*##+ *(?:Arguments|Parameters)[^\n]*\n(.*?)(?=^\s*##|\Z)',body,re.S|re.M|re.I)
    if not ss: continue
    known={x[1]:x for g in ss for x in g.params if x[1]}; listed={}
    for b in sec:
        for l in b.split('\n'):
            k=re.match(r'^\s*[*-]\s+(.*?)(?<!:):(?=\s|$)',l)
            if not k: continue
            q=parse('void f('+re.sub(r'\s+\([\d, and-]+\)$','',k.group(1).replace('`',''))+');')
            if re.search(r'\band so on\b',k.group(1)): break
            if q and q.params and q.params[0][0]!='a':
                for x in q.params:
                    if x[1]: listed[x[1]]=x
    for a in known:
        rest='\n'.join(l for l in body.split('\n') if not re.match(r'^\s*(\d+\. )?`?[\w<>@&\[\]: ]*\(.*;`?$',l))
        if a not in listed and a!='other' and not re.search(r'\b%s\b'%a,rest) and not(own[rel] is None and not sec): rep('ARGS',own[rel] or 'global','undescribed argument: '+a,rel)
    for a,x in listed.items():
        if a not in known: rep('ARGS',own[rel] or 'global','described argument is in no signature: '+a,rel)
        elif not any((x[0]==y[0] or re.sub('&.*','',y[0]) in nt(re.sub('&(in|out|inout)$','',x[0])).split('/')) and x[2]==y[2] for g in ss for y in g.params if y[1]==a): rep('ARGS',own[rel] or 'global','argument described as "%s %s%s", signature says "%s %s%s"'%(x[0],a,' = '+x[2] if x[2] else '',known[a][0],a,' = '+known[a][2] if known[a][2] else ''),rel)
    if sec==[] and '/Events/' not in rel and own[rel] is None and known: rep('ARGS','global','no Arguments section: '+', '.join(known),rel)
    if re.search(r'\.nvgt$',rel) and not rel.endswith('.nvgt') or not re.search(r'\.(nvgt|md)$',rel): rep('FILE','page','extension is ignored by docgen',rel)
n=collections.Counter(k for k,*_ in out)
print('strict:',' '.join('%s %d'%(k,n[k]) for k in('MISSING','MISMATCH','GHOST','ARGS','FILE')))
for k,w,m,p in out: print(k,'|',w,'|',m,'|',p)
