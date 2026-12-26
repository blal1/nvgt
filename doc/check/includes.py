"""usage: includes.py ROOT [filter...]   coverage of the include and plugin documentation.
Lists every public symbol of release/include, extra/includes (parsed) and of the plugins (Register* calls) that its documentation folder
doesn't mention (MISSING), mentions without a signature (NOSIG, callables only) or documents with another signature (DIFF).
Also ABSENT: signatures documented that don't exist in the source. -v prints everything, without it only the totals per library and the lists."""
import sys,os,re,io,glob
root=sys.argv[1]; filt=[a for a in sys.argv[2:] if a[0]!='-']
rd=lambda p: io.open(p,encoding='utf-8-sig',errors='replace').read().replace('\r\n','\n')
REF=os.path.join(root,'doc','src','references')
TOK=re.compile(r'"""(?:.|\n)*?"""|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*(?:.|\n)*?\*/')
def nocom(t): return TOK.sub(lambda m:m.group(0) if m.group(0)[0] in '"\'' else re.sub(r'[^\n]','',m.group(0)) or ' ',t)
LEX=re.compile(r'"""(?:.|\n)*?"""|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|\w+(?:\.\d\w*)?|&\s*(?:in\b|out\b|inout\b)?|::|[^\s\w]')
def norm(s):
    s=s.replace('array<','array <'); t=[re.sub(r'\s','',x) for x in LEX.findall(s)]
    return ''.join((' ' if i and re.match(r'\w',x) and re.match(r'\w',t[i-1][-1]) else '')+x for i,x in enumerate(t))
def splitargs(s):
    out=[];d=0;c=''
    for x in LEX.findall(s):
        if x in '([{<' and len(x)==1: d+=1
        elif x in ')]}>' and len(x)==1: d-=1
        if x==',' and d<=0: out.append(c); c=''
        else: c+=(' ' if c and re.match(r'\w',x) and re.match(r'[\w"]',c[-1]) else '')+x
    if c.strip(): out.append(c)
    return out
def ptype(a):
    """type and default of a parameter, without its name"""
    d=''
    m=re.match(r'((?:"(?:\\.|[^"\\])*"|[^="])*?)=(?!=)(.*)$',a,re.S)
    if m: a,d=m.groups()
    t=LEX.findall(a)
    t=[re.sub(r'\s','',x) for x in t]
    if t and re.match(r'[A-Za-z_]\w*$',t[-1]) and len(t)>1 and not (t[-2] in ('const','::') or t[:-1]==['const']): t=t[:-1]
    s=norm(' '.join(t)).replace('array<string>','string[]')
    s=re.sub(r'array<([\w@]+)>',r'\1[]',s)
    s=s.replace('+','').replace('const ','const~').replace(' ','')
    s=re.sub(r'^const~(?=(u?int\d*|bool|float|double)\b(?!&|\[))','',s).replace('~',' ')
    s=re.sub(r'\bint32\b','int',s); s=re.sub(r'\buint32\b','uint',s)
    d=norm(d); d="''" if d=='""' else d; d=re.sub(r'(\d)\.0*f?$',r'\1.0',d); d=re.sub(r'(\.\d+)f$',r'\1',d); d=re.sub(r'(\.\d*?[1-9])0+$',r'\1',d)
    return s+('='+d if d else '')
def sig(args):
    a=args.strip()
    if a in ('','void'): return ()
    return tuple(ptype(x) for x in splitargs(a))
def parse(text):
    """yields (kind, owner, name, args or None, line)"""
    text=nocom(text); text=re.sub(r'^[ \t]*#[^\n]*','',text,flags=re.M)
    toks=[(m.group(0),m.start()) for m in re.finditer(r'"""(?:.|\n)*?"""|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|\w+|::|[^\s\w]',text)]
    out=[]; n=len(toks)
    def skip(i,o,c):
        d=0
        while i<n:
            if toks[i][0]==o: d+=1
            elif toks[i][0]==c:
                d-=1
                if d==0: return i+1
            i+=1
        return n
    def src(a,b): return text[toks[a][1]:toks[b][1]] if b<n else text[toks[a][1]:]
    def line(i): return text.count('\n',0,toks[i][1])+1
    def block(i,owner,cls,ns):
        priv=False
        while i<n and toks[i][0]!='}':
            t=toks[i][0]
            if t==';': i+=1; continue
            st=i; mods=set()
            while toks[i][0] in ('private','protected','shared','external','abstract','mixin','final'): mods.add(toks[i][0]); i+=1
            t=toks[i][0]
            if t=='namespace':
                nm=''; i+=1
                while toks[i][0]!='{': nm+=toks[i][0]; i+=1
                i=block(i+1,nm,None,nm)+1; continue
            if t in ('class','interface'):
                nm=toks[i+1][0]; j=i+2
                while toks[j][0] not in '{;': j+=1
                bases=[toks[k][0] for k in range(i+3,j) if toks[k][0]!=',']
                out.append((t,ns,nm,None,line(i),bases)); i=j+1
                if toks[j][0]=='{': i=block(j+1,nm,nm,ns)+1
                continue
            if t=='enum':
                nm=toks[i+1][0] if toks[i+1][0]!='{' else ''; j=i
                while toks[j][0]!='{': j+=1
                out.append(('enum',ns,nm,None,line(i),[])); e=skip(j,'{','}'); k=j+1; want=True; d=0
                while k<e-1:
                    if want: out.append(('enumval',nm,toks[k][0],None,line(k),[])); want=False
                    if toks[k][0]=='(': d+=1
                    if toks[k][0]==')': d-=1
                    if toks[k][0]==',' and d==0: want=True
                    k+=1
                i=e; continue
            if t in ('typedef','import','using'):
                while toks[i][0]!=';': i+=1
                continue
            kind='func'
            if t=='funcdef': kind='funcdef'; i+=1
            if t=='[':   # metadata
                i=skip(i,'[',']'); continue
            j=i; d=0
            while j<n and not (toks[j][0] in ('(','=',';','{') and d==0): 
                j+=1
            nm=toks[j-1][0]; hidden=bool(mods&{'private','protected'})
            x=toks[j][0]
            if x=='(':
                e=skip(j,'(',')'); args=src(j+1,e-1) if e-1>j+1 else ''
                k=e
                isvar=False
                # a constructor style variable: type name(args);
                while k<n and toks[k][0] not in ('{',';'): k+=1
                if toks[k][0]==';' and cls is None and kind=='func' or (toks[k][0]==';' and cls and j-1>i and re.match(r'["\d]|$',args.strip() or '0') and args.strip()): isvar=True
                if nm==cls and toks[j-2][0]=='~': i=skip(k,'{','}') if toks[k][0]=='{' else k+1; continue
                if not hidden: out.append(('var' if isvar else ('ctor' if nm==cls else kind),owner,nm,None if isvar else args,line(j),[] ,src(i,j-1).strip()))
                i=skip(k,'{','}') if toks[k][0]=='{' else k+1
                continue
            if x=='{':
                if not hidden: out.append(('var',owner,nm,None,line(j),[],src(i,j-1)))
                i=skip(j,'{','}'); continue
            # variables, maybe several
            k=j; names=[nm]; d=0
            while toks[k][0]!=';' or d:
                if toks[k][0] in '([{': d+=1
                if toks[k][0] in ')]}': d-=1
                if toks[k][0]==',' and d==0: names.append(toks[k+1][0] if toks[k+1][0]!='@' else toks[k+2][0])
                k+=1
            if not hidden:
                ty=src(i,j-1).split(',')[0]; ty=re.sub(r'\s+\w+\s*$','',ty) if ',' in src(i,j) and len(names)>1 or ',' in src(i,j-1) else ty
                for q in names: out.append(('var',owner,q,None,line(j),[],ty))
            i=k+1
        return i
    i=0
    while i<n: i=block(i,'',None,'')+1
    return out
def cstr(s): return ''.join(re.sub(r'\\(.)',r'\1',x) for x in re.findall(r'"((?:\\.|[^"\\])*)"',s))
def regs(text,consts):
    text=nocom(text); out=[]
    for m in re.finditer(r'#define (\w+)\((\w+), (\w+)\)((?:[^\n]*\\\n)+[^\n]*)',text): # a macro registering a property
        mac,a,b,body=m.groups()
        def one(u):
            q=body.replace('\\\n','\n')
            for w,v in ((a,u.group(1)),(b,u.group(2))): q=re.sub(r'"\s*#%s\b\s*"'%w,v.strip(),q); q=re.sub(r'#%s\b\s*"'%w,'"'+v.strip(),q); q=re.sub(r'"\s*#%s\b'%w,v.strip()+'"',q)
            return q.replace('\n',' ')
        text=text.replace(m.group(0),''); text=re.sub(r'(?m)^\s*%s\(([^,\n]+),\s*([^)\n]+)\)'%mac,one,text)
    for m in re.finditer(r'\bRegister(ObjectType|Enum|EnumValue|Funcdef|GlobalFunction|GlobalProperty|ObjectMethod|ObjectBehaviour|ObjectProperty|InterfaceMethod|Interface)\s*\(',text):
        i=m.end(); 
        d=1; j=i
        for x in re.finditer(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\])*\'|[()]',text[i:]):
            if x.group(0)=='(': d+=1
            elif x.group(0)==')':
                d-=1
                if d==0: j=i+x.start(); break
        a=splitargs(text[i:j]); 
        if not a: continue
        ln=text.count('\n',0,m.start())+1; k=m.group(1)
        g=lambda q: cstr(a[q]) if '"' in a[q] else consts.get(a[q].strip(),a[q].strip())
        def f(kind,own,decl):
            q=re.match(r'\s*(.*?)([~\w]+)\s*\(((?:[^()"]|"[^"]*"|\([^()]*\))*)\)\s*(.*)$',decl,re.S)
            if q: out.append((kind,own,q.group(2),q.group(3),ln,[],q.group(1)))
        if k=='ObjectType' : out.append(('class','',re.sub(r'<.*','',g(0)),None,ln,[]))
        elif k=='Enum': out.append(('enum','',g(0),None,ln,[]))
        elif k=='EnumValue': out.append(('enumval',g(0),g(1),None,ln,[]))
        elif k=='Funcdef': f('funcdef','',g(0))
        elif k=='GlobalFunction': f('func','',g(0))
        elif k=='GlobalProperty': out.append(('var','',re.findall(r'\w+',g(0))[-1],None,ln,[],re.sub(r'\w+\s*$','',g(0))))
        elif k=='ObjectMethod': f('func',g(0),g(1))
        elif k=='ObjectProperty': out.append(('var',g(0),re.findall(r'\w+',g(1))[-1],None,ln,[],re.sub(r'\w+\s*$','',g(1))))
        elif k=='ObjectBehaviour' and re.search(r'FACTORY|CONSTRUCT',a[1]) and len(a)>2:
            q=re.match(r'[^(]*\((.*)\)',g(2),re.S)
            if q: out.append(('ctor',g(0),g(0),q.group(1),ln,[],''))
    return out
def rtype(t):
    t=re.sub(r'^\s*\d+\.\s*','',t); t=re.sub(r'\b(private|protected|final|shared|override|funcdef)\b','',t)
    t=re.sub(r'array<([\w@]+)>',r'\1[]',t); t=re.sub(r'array<([\w@\[\]]+)>',r'\1[]',t)
    return norm(re.sub(r'array<([\w@]+)>',r'\1[]',t)).replace('int32','int').replace('+','').strip().removeprefix('const ') if not t.strip().endswith(('@','&')) else norm(re.sub(r'array<(.+)>',r'\1[]',t)).replace('+','')
def docvars(files):
    r={}
    for f,t in files.items():
        if f.endswith('.nvgt'):
            m=re.match(r'\s*/\*\*.*?\*/',t,re.S); t=m.group(0) if m else ''
        for ty,o,n in re.findall(r'(?m)^[ \t]*`?((?:const )?[\w@&\[\]<>]+) ((?:\w+::)*)(\w+)(?: = [^;`]+)?;`?[ \t]*$',t):
            if ty not in ('return','delete'): r.setdefault(n,[]).append((o[:-2].split('::')[-1],rtype(ty),f))
    return r
INTERNAL=[re.compile(l.split('#')[0].strip()+'$') for l in rd(os.path.join(os.path.dirname(os.path.abspath(__file__)),'includes_internal.txt')).split('\n') if l.split('#')[0].strip()]
def docs(folder):
    files={}
    for dp,_,fn in os.walk(folder):
        for f in fn:
            if f.endswith(('.md','.nvgt')): files[os.path.relpath(os.path.join(dp,f),folder).replace('\\','/')]=rd(os.path.join(dp,f))
    return files
SIGRE=re.compile(r'(?:([\w<>\[\]@]+(?:\s*&(?:in|out)?)?)\s+)?((?:\w+\s*::\s*)*)([~\w]+)\s*\(')
def docsigs(files):
    """name -> list of (owner, sig, file); only from inline code and fences which look like declarations"""
    r={}
    for f,t in files.items():
        if f.endswith('.nvgt'):
            m=re.match(r'\s*/\*\*.*?\*/',t,re.S); t=m.group(0) if m else ''
            t=re.sub(r'(?m)^[ \t]*(?:\d+\. )?((?:const )?[\w@&\[\]<>:~]+(?: [\w@:&~]+)*\(.*\)(?: const| property)*);?[ \t]*$',r'`\1;`',t)
            t=re.sub(r'(?m)^[ \t]*(?:\d+\. )?((?:const )?[\w@&\[\]<>:]+ [\w:]+(?: = [^;]+)?;)[ \t]*$',r'`\1`',t)
        chunks=re.findall(r'(?<!`)`([^`\n]+)`(?!`)',t)
        t2=re.sub(r'(?<!`)`([^`\n]+)`(?!`)','',t)
        for b in re.findall(r'^[ \t]*```[^\n]*\n(.*?)^[ \t]*```',t2,re.S|re.M):
            if not re.search(r'\bmain\s*\(',b): chunks+=b.split('\n')
        for c in chunks:
            for part in re.findall(r'(?:"(?:\\.|[^"\\])*"|[^;"])+',c):
                q=re.match(r'\s*(.*?)((?:\w+\s*::\s*)*)([~\w]+)\s*\(((?:[^()"]|"(?:\\.|[^"\\])*"|\((?:[^()"]|"[^"]*")*\))*)\)\s*(const|property|override|final|\s)*$',part,re.S)
                if q:
                    try: s=sig(q.group(4))
                    except Exception: continue
                    r.setdefault(q.group(3),[]).append((re.sub(r'\s|::$','',q.group(2)).split('::')[-1],s,f,q.group(4),q.group(1)))
    return r
SKIPOPS=re.compile(r'^op(?!Index$|Call$|Impl|Conv|Add|Assign|Equals|Cmp|For)')
OPSYM={'opIndex':['['],'opCall':['('],'opAssign':['='],'opEquals':['=='],'opCmp':['<'],'opAdd':['+'],'opSub':['-'],'opMul':['*'],'opDiv':['/'],'opMod':['%'],'opPow':['**'],'opNeg':['-'],'opCom':['~','bitwise'],'opPreInc':['++'],'opPostInc':['++'],'opPreDec':['--'],'opPostDec':['--'],'opAnd':['&'],'opOr':['|'],'opXor':['^'],'opShl':['<<'],'opShr':['>>'],'opUShr':['>>>']}
for k in list(OPSYM):
    if k in('opAdd','opSub','opMul','opDiv','opMod','opPow','opAnd','opOr','opXor','opShl','opShr','opUShr'): OPSYM[k+'Assign']=[OPSYM[k][0]+'=','+=']; OPSYM[k+'_r']=OPSYM[k]
def owntext(fs,owner):
    return '\n'.join(t for f,t in fs.items() if owner.lower() in [re.sub(r'^!|\.\w+$','',p).lower() for p in f.split('/')]) or '\n'.join(fs.values())
PACK=re.compile(r'^(pack_interface|pack_file|pack)@')
def same_sig(src,doc):
    """? stands for any type in the documentation, integer for any integer type; const T& is the same as const T&in for the caller, a name given to an empty array too"""
    if len(src)!=len(doc): return False
    f=lambda x: re.sub(r'(const [^&]*&)in\b',r'\1',x).replace('=@','=')
    for a,b in zip(src,doc):
        a,b=PACK.sub('pack@',f(a)),PACK.sub('pack@',f(b)) # the pack type depends on the plugin in use
        if a==b or b.startswith('?') and not a.startswith(('int64=','bool=')): continue
        if b=='integer' and re.match(r'u?int\d*$',a): continue
        if b.endswith('={}') and re.match(re.escape(b[:-2])+r'\w+_default$',a): continue
        return False
    return True
def check(name,syms,folder,srcname):
    fs=docs(folder) if folder else {}
    if srcname=='legacy_sound_pool.nvgt': fs.update(docs(globals()['folder']('include','sound_pool.nvgt'))) # the same class, the page of the include lists the differences
    words=set(); own={}
    for f,t in fs.items():
        w=set(re.findall(r'\w+',f+' '+t))
        for a,b,c in re.findall(r'\b([A-Z_]+)(\d) to \1(\d)\b',t): w|={a+str(k) for k in range(int(b),int(c)+1)}
        words|=w
        for p in f.split('/'): own.setdefault(re.sub(r'^!|\.\w+$','',p).lower(),set()).update(w)
    if srcname=='legacy_sound_pool.nvgt': own['sound_pool']|=set(re.findall(r'\w+',next(iter(docs(folder).values()))))
    ds=docsigs(fs); dv=docvars(fs); miss=[];nosig=[];diff=[];tot=0
    seen=set(); bases={s[2]:s[5] for s in syms if s[0] in('class','interface')}
    allsig={}
    for s in syms:
        if s[0] in ('func','ctor','funcdef'): allsig.setdefault((s[1],s[2]),[]).append(sig(s[3]))
    for s in syms:
        kind,owner,nm,args,ln=s[:5]
        if not nm: continue
        key=(kind if kind!='var' else 'v',owner,nm,sig(args) if args is not None else None)
        if key in seen: continue
        seen.add(key); base=re.sub(r'^(get|set)_','',nm)
        full=srcname.replace('.nvgt','')+'/'+(owner+'::' if owner else '')+nm; internal=nm.startswith('_') or any(x.match(full) or args is not None and x.match(full+'('+', '.join(sig(args))+')') for x in INTERNAL)
        if internal: G[5]+=1; continue
        if owner and any((owner+'::'+nm) in t for t in fs.values()) and args is None: tot+=1; continue # named with its class, on another page
        if nm=='main' or kind=='ctor' and sig(args) in ((owner+'&',),(owner+'&in',)): continue # copy constructors
        if kind=='ctor' and not sig(args): continue
        tot+=1; tag='%s%s (%s:%d)'%(owner+'::' if owner else '',nm+('('+', '.join(sig(args))+')' if args is not None else ''),srcname,ln)
        w=words
        if owner in bases or kind=='ctor':
            c=own.get(owner.lower())
            if c: w=set(c)
            todo=list(bases.get(owner,[]))
            while todo:
                b=todo.pop(); todo+=bases.get(b,[])
                if any(z[1]==b and z[2]==nm for z in syms): w|=own.get(b.lower(),set())
        op=nm.startswith(('op','get_op','set_op')) and re.search('op[A-Z]',nm)
        if op:
            t=nm.replace('get_','').replace('set_','')
            if t in OPSYM and any(re.search(r'`[^`\n]*'+re.escape(y)+r'[^`\n]*`',owntext(fs,owner)) for y in OPSYM[t]): continue
            if ('Conv' in t or 'Cast' in t) and re.search(r'(?i)\bconver[st]|\bcasts?\b',owntext(fs,owner)): continue
            if nm in w: continue
            miss.append(tag); continue
        if nm not in w and base not in w: miss.append(tag); continue
        ret=rtype(s[6]) if len(s)>6 and kind!='ctor' else None
        if args is None:
            b=nm if nm in dv else base; l=[x for x in dv.get(b,[]) if not owner or x[0]==owner or (not x[0] and re.search(r'(?i)(^|/)!?%s(/|\.)'%owner,x[2]))]
            if ret and kind=='var' and l and PACK.sub('pack@',ret) not in [PACK.sub('pack@',x[1]) for x in l]: diff.append('type %s %s\n      documented: %s'%(ret,tag,' | '.join(sorted({x[1] for x in l}))))
            continue
        if nm!=base and base in w and (nm not in w or (nm,len(sig(args))) in (('set_'+base,1),('get_'+base,0)) and base in dv): continue   # documented as a property
        have=[x for x in ds.get(nm,[]) if not x[0] or not owner or x[0]==owner or kind=='ctor' or owner not in bases]
        if not have:
            if not re.match(r'(get|set)_',nm): nosig.append(tag)
            continue
        same=[x for x in have if same_sig(sig(args),x[1])]
        if same:
            rr={PACK.sub('pack@',rtype(x[4])) for x in same}
            if ret and PACK.sub('pack@',ret) not in rr and rr!={''}: diff.append('returns %s %s\n      documented: %s'%(ret,tag,' | '.join(sorted(rr))))
            continue
        diff.append(tag+'\n      documented: '+' | '.join(sorted({'('+', '.join(x[1])+')' for x in have if x[1] not in allsig.get((owner,nm),[])})or{'(only other overloads)'}))
    absent=[]
    known={s[2] for s in syms}; owners={s[1] for s in syms}
    for nm,l in ds.items():
        for o,sg,f,_,ret in l:
            if o in owners and o and (o,nm) not in allsig and nm not in known: absent.append('%s::%s (%s)'%(o,nm,f))
    return tot,miss,nosig,diff,absent
def folder(kind,name):
    for d in os.listdir(os.path.join(REF,kind)):
        p=os.path.join(REF,kind,d)
        if os.path.isdir(p) and (d==name or d.endswith('('+name+')')): return p
G=[0,0,0,0,0,0]
def report(name,syms,fold,src):
    r=check(name,syms,fold,src)
    for i in range(5): G[i]+=r[i] if i==0 else len(r[i])
    ov='' if fold else '  NO FOLDER'
    if fold and not re.search(r'\b(void|int)\s+main\s*\(',''.join(docs(fold).values())): ov+='  NO COMPLETE PROGRAM'
    print('## %s: %d symbols, %d missing, %d without signature, %d different, %d absent%s'%(name,r[0],len(r[1]),len(r[2]),len(r[3]),len(r[4]),ov))
    if '-q' in sys.argv: return
    for t,l in zip(('MISSING','NOSIG','DIFF','ABSENT'),r[1:]):
        for x in l: print('  ',t,x)
for p in sorted(glob.glob(os.path.join(root,'release','include','*.nvgt'))+glob.glob(os.path.join(root,'extra','includes','*.nvgt'))):
    n=os.path.basename(p)
    if filt and not any(f in n for f in filt): continue
    report(n,parse(rd(p)),folder('include',n),n)
PL={'legacy_sound':'plugin/legacy_sound','notifications':'plugin/notifications','nvgt_phonon':'plugin/phonon','redis':'plugin/redis','systemd_notify':'plugin/systemd_notify','test_plugin':'plugin/test_plugin','nvgt_curl':'extra/plugin/integrated/curl','git2nvgt':'extra/plugin/integrated/git','nvgt_sqlite':'extra/plugin/integrated/sqlite','unicode':'extra/plugin/integrated/unicode'}
for n,d in PL.items():
    if filt and not any(f in n for f in filt): continue
    s=[]
    for p in sorted(glob.glob(os.path.join(root,d,'*.cpp'))):
        t=rd(p); s+=regs(t,dict((a,b) for a,b in re.findall(r'(\w+)\s*=\s*"([^"]*)"',t)))
    report(n,s,folder('plugin',n),d.split('/')[-1])
print('TOTAL: %d symbols, %d missing, %d without signature, %d different, %d absent, %d internal left out'%tuple(G))
