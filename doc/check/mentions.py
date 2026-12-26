"""usage: mentions.py ROOT PREDEFINED [path substring...]   names written as `name()` or `class::member` in the prose of doc/src that neither the engine, an include, a plugin page nor the page's own code defines"""
import sys,os,re,io
root,pre=sys.argv[1:3]; filt=sys.argv[3:]; src=os.path.join(root,'doc','src')
def rd(p): return io.open(p,encoding='utf-8-sig',errors='replace').read().replace('\r\n','\n')
P=rd(pre); names=set(re.findall(r'\w+',P)); names|={re.sub('^[gs]et_','',x) for x in names}; mem={}; c=None
for l in P.split('\n'):
    m=re.match(r'\s*(?:class|enum) (\w+)',l)
    if m: c=m.group(1); mem.setdefault(c,set()); continue
    if l.startswith('}'): c=None
    if c: mem[c].update(re.findall(r'\w+',l.split('=')[0]))
for d in('release/include','extra/includes'):
    for dp,_,fn in os.walk(os.path.join(root,d)):
        for f in fn:
            if f.endswith('.nvgt'): names.update(re.findall(r'\w+',rd(os.path.join(dp,f))))
for d in('plugin','extra/plugin'):
    for dp,_,fn in os.walk(os.path.join(root,d)):
        for f in fn:
            if f.endswith(('.cpp','.h')) and 'integrated' in dp.replace('\\','/')+'/integrated': names.update(w for s in re.findall(r'"([^"\n]*\([^"\n]*)"',rd(os.path.join(dp,f))) for w in re.findall(r'\w+',s))
n=0
for dp,_,fn in os.walk(src):
    for f in fn:
        p=os.path.join(dp,f); rel=os.path.relpath(p,src).replace('\\','/')
        if not f.endswith(('.md','.nvgt')) or 'Changelog' in f or filt and not any(x in rel for x in filt): continue
        t=rd(p)
        if f.endswith('.nvgt'): m=re.match(r'\s*/\*\*(.*?)\*/',t,re.S); body=m.group(1) if m else ''; code=t[m.end():] if m else t
        else: code='\n'.join(re.findall(r'^\s*```.*?^\s*```',t,re.S|re.M)); body=re.sub(r'^\s*```.*?^\s*```','',t,flags=re.S|re.M)
        own=set(re.findall(r'\w+',code)); bad=set()
        for x in re.findall(r'(?<![\w.:])(\w+)\(\)',body):
            if x not in names and x not in own: bad.add(x+'()')
        for a,b in re.findall(r'\b(\w+)(?:::|\.)(\w+)\b',body):
            if a in mem and b not in mem[a] and 'get_'+b not in mem[a] and 'set_'+b not in mem[a] and b not in('md','nvgt',a): bad.add(a+'::'+b)
        for x in re.findall(r'`([A-Z][A-Z0-9]+_[A-Z0-9_]+)`',body):
            if x not in names and x not in own and not any(k.startswith(x) for k in ()): bad.add(x)
        for x in sorted(bad): n+=1; print(rel,'|',x)
print(n,'unknown names')
