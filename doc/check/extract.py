"""usage: extract.py ROOT OUT [path-filter-substring...]  Extracts doc examples into OUT, resolving includes."""
import sys,os,re,io
root,out=sys.argv[1:3]; filt=sys.argv[3:]
src=os.path.join(root,'doc','src'); incs=[os.path.join(root,'release','include'),os.path.join(root,'extra','includes')]
os.makedirs(out,exist_ok=True)
for f in os.listdir(out):
    if f.startswith(('ex_','list')): os.remove(os.path.join(out,f))
def rd(p): return io.open(p,encoding='utf-8-sig',errors='replace').read().replace('\r\n','\n')
def strip(code,done,secs,base,miss):
    def inc(m):
        n=m.group(1).strip()
        for d in [base]+incs:
            p=os.path.join(d,n)
            if os.path.isfile(p):
                k=os.path.normcase(os.path.abspath(p))
                if k not in done:
                    done.add(k); t=strip(rd(p),done,secs,os.path.dirname(p),miss); secs.append((n,t))
                return ''
        miss.append(n); return ''
    code=re.sub(r'^[ \t]*#if_not[ \t]+\w+[ \t]*$(.*?)^[ \t]*#endif[ \t]*$',r'\1',code,flags=re.M|re.S)
    code=re.sub(r'^[ \t]*#if[ \t]+\w+[ \t]*$.*?^[ \t]*#endif[ \t]*$',lambda m:'\n'*m.group(0).count('\n'),code,flags=re.M|re.S)
    code=re.sub(r'^[ \t]*#include[ \t]*["<]([^">]+)[">].*$',inc,code,flags=re.M)
    return re.sub(r'^[ \t]*#(pragma|!).*$','',code,flags=re.M)
exs=[]
for dp,dn,fn in os.walk(src):
    for f in sorted(fn):
        p=os.path.join(dp,f); rel=os.path.relpath(p,src).replace('\\','/')
        if filt and not any(x in rel for x in filt): continue
        if f.lower().endswith('.nvgt'):
            t=rd(p); m=re.match(r'\s*/\*\*.*?\*/',t,re.S)
            body=t[m.end():] if m else t
            exs.append((rel,1+(t[:m.end()].count('\n') if m else 0),body,True))
        elif f.endswith('.md'):
            t=rd(p)
            for m in re.finditer(r'^([ \t]*)```([^\n`]*)\n(.*?)^[ \t]*```[ \t]*$',t,re.S|re.M|re.I):
                if m.group(2).strip().lower() not in('','nvgt','angelscript','cpp','c++'): continue
                exs.append((rel,1+t[:m.start(3)].count('\n'),m.group(3),m.group(2).strip().lower()=='nvgt'))
lst=[]; n=0
for rel,line,code,tagged in exs:
    if not re.search(r'\b(int|void)\s+main\s*\(|\bapp_init\s*\(',code): kind='frag'
    else: kind='full'
    if not code.strip(): continue
    if not tagged and kind=='frag': continue
    secs=[]; miss=[]; body=strip(code,set(),secs,src,miss); secs.append(('example',body))
    files=[]
    for i,(nme,t) in enumerate(secs):
        fnm='ex_%05d_%02d'%(n,i); io.open(os.path.join(out,fnm),'w',encoding='utf-8',newline='\n').write(t); files.append(fnm+'|'+nme)
    lst.append('\t'.join([rel,str(line),kind,'tag' if tagged else 'untag',(';'.join(miss) or '-'),';'.join(files)])); n+=1
io.open(os.path.join(out,'list.txt'),'w',encoding='utf-8',newline='\n').write('\n'.join(lst))
print(n,'examples')
