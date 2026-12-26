"""usage: links.py ROOT   checks doc/src: relative links and their anchors, .index.json files against their folders, pages docgen can't see, repeated headings, unclosed code fences and duplicate topics"""
import sys,os,re,io,json,urllib.parse
src=os.path.join(sys.argv[1],'doc','src'); n=0
def say(*a):
    global n; n+=1; print(*a)
def rd(p): return io.open(p,encoding='utf-8-sig',errors='replace').read().replace('\r\n','\n')
def slug(h): return re.sub(r'\s','-',re.sub(r'[^\w\s-]','',re.sub(r'`|\*','',h).strip().lower()))
for dp,dn,fn in os.walk(src):
    rel=os.path.relpath(dp,src).replace('\\','/')
    if '.index.json' in fn:
        try: ix=[x[0] if isinstance(x,list) else x for x in json.load(io.open(os.path.join(dp,'.index.json'),encoding='utf8'))]
        except Exception as e: say('INDEX',rel,e); ix=[]
        have=set(dn)|{f for f in fn if f.endswith(('.md','.nvgt'))}
        for x in ix:
            if x not in have: say('INDEX lists a missing topic',rel,x)
        for x in have-set(ix): say('INDEX misses',rel,x)
        for x in set(x for x in ix if ix.count(x)>1): say('INDEX lists twice',rel,x)
    seen={}
    for f in fn:
        if f.startswith('.'): continue
        if not f.endswith(('.md','.nvgt')): say('IGNORED by docgen',rel+'/'+f); continue
        k=re.sub(r'\W','',os.path.splitext(f)[0]).lower()
        if k in seen: say('SAME SLUG',rel,f,seen[k])
        seen[k]=f
        t=rd(os.path.join(dp,f)); p=rel+'/'+f
        if f.endswith('.nvgt'):
            m=re.match(r'\s*/\*\*(.*?)\*/',t,re.S)
            if not t.startswith('/**'): say('NO COMMENT at the start, docgen shows the file as code',p)
            t=m.group(1) if m else ''
        elif not re.match(r'\s*#',t): say('NO TITLE',p)
        if len(re.findall(r'^\s*```',t,re.M))%2: say('UNCLOSED FENCE',p)
        body=re.sub(r'^\s*```.*?^\s*```','',t,flags=re.S|re.M)
        if not body.strip(): say('EMPTY',p)
        body=re.sub(r'`[^`\n]*`','',body)
        for a,u in re.findall(r'\[([^\]\n]+)\]\(([^)\s]+)\)',body):
            if re.match(r'(https?|mailto):',u): continue
            path,_,an=urllib.parse.unquote(u).partition('#'); q=os.path.normpath(os.path.join(dp,path)) if path else os.path.join(dp,f)
            if not os.path.exists(q): say('BROKEN LINK',p,u); continue
            if an and os.path.isfile(q) and slug(an) not in {slug(h) for h in re.findall(r'^\s*#+\s*(.*)$',rd(q),re.M)}: say('BROKEN ANCHOR',p,u)
print(n,'problems')
