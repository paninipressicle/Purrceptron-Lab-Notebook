import re, sys, math, json
src=open(sys.argv[1]).read()
def parse(s):
    tok=re.compile(r'\(|\)|"(?:[^"\\]|\\.)*"|[^\s()]+')
    stack=[[]]
    for m in tok.finditer(s):
        t=m.group(0)
        if t=='(':
            stack.append([])
        elif t==')':
            x=stack.pop(); stack[-1].append(x)
        else:
            stack[-1].append(t.strip('"') if t.startswith('"') else t)
    return stack[0][0]
root=parse(src)
def find(node,name): return [c for c in node if isinstance(c,list) and c and c[0]==name]
def get(node,name):
    r=find(node,name); return r[0] if r else None
X0,Y0=100.395,142.8   # board origin: u=x-X0, v=Y0-y
def tr(x,y,rot,lx,ly):
    a=math.radians(rot)
    return (x + lx*math.cos(a) + ly*math.sin(a), y - lx*math.sin(a) + ly*math.cos(a))
out=[]
for fp in find(root,'footprint'):
    at=get(fp,'at'); x,y=float(at[1]),float(at[2]); rot=float(at[3]) if len(at)>3 else 0
    ref=''
    for p in find(fp,'property'):
        if p[1]=='Reference': ref=p[2]
    pads=[]
    for p in find(fp,'pad'):
        pat=get(p,'at'); sz=get(p,'size'); typ=p[2]
        lx,ly=float(pat[1]),float(pat[2]); prot=float(pat[3]) if len(pat)>3 else 0
        gx,gy=tr(x,y,rot,lx,ly)
        sx,sy=float(sz[1]),float(sz[2])
        # pad rotation absolute (pad at rot includes fp rot in kicad files)
        a=math.radians(prot)
        hx=abs(sx/2*math.cos(a))+abs(sy/2*math.sin(a)); hy=abs(sx/2*math.sin(a))+abs(sy/2*math.cos(a))
        drill=get(p,'drill')
        pads.append(dict(type=typ,u=gx-X0,v=Y0-gy,hu=hx,hv=hy,drill=(drill[1] if drill and len(drill)>1 else None)))
    out.append(dict(ref=ref,u=x-X0,v=Y0-y,rot=rot,pads=pads))
json.dump(out,open('pads.json','w'),indent=0)
# edge analysis
W,H=90.0,80.0
def report(edge):
    items=[]
    for f in out:
        for p in f['pads']:
            if edge=='u0': d=p['u']-p['hu']; lo,hi=p['v']-p['hv'],p['v']+p['hv']
            if edge=='u90': d=W-(p['u']+p['hu']); lo,hi=p['v']-p['hv'],p['v']+p['hv']
            if edge=='v0': d=p['v']-p['hv']; lo,hi=p['u']-p['hu'],p['u']+p['hu']
            if edge=='v80': d=H-(p['v']+p['hv']); lo,hi=p['u']-p['hu'],p['u']+p['hu']
            if d<4.0: items.append((round(lo,1),round(hi,1),round(d,2),f['ref'],p['type']))
    items.sort()
    print('EDGE',edge)
    for it in items: print('   ',it)
for e in ['u0','u90','v0','v80']: report(e)

# courtyard boxes in board-local coordinates
cy=[]
for fp in find(root,'footprint'):
    at=get(fp,'at'); x,y=float(at[1]),float(at[2]); rot=float(at[3]) if len(at)>3 else 0
    ref=''
    for p in find(fp,'property'):
        if p[1]=='Reference': ref=p[2]
    xs=[];ys=[]
    for g in fp:
        if isinstance(g,list) and g and g[0] in ('fp_line','fp_rect','fp_circle','fp_poly','fp_arc'):
            l=get(g,'layer')
            if l and 'CrtYd' in l[1]:
                for c in g:
                    if isinstance(c,list) and c[0] in ('start','end','center','mid'):
                        xs.append(float(c[1])); ys.append(float(c[2]))
                    if isinstance(c,list) and c[0]=='pts':
                        for q in c[1:]:
                            xs.append(float(q[1])); ys.append(float(q[2]))
    if not xs: continue
    gx=[];gy=[]
    for cx in (min(xs),max(xs)):
        for cyy in (min(ys),max(ys)):
            X,Y=tr(x,y,rot,cx,cyy); gx.append(X-X0); gy.append(Y0-Y)
    cy.append(dict(ref=ref,u0=min(gx),u1=max(gx),v0=min(gy),v1=max(gy)))
json.dump(cy,open('courtyards.json','w'),indent=0)
