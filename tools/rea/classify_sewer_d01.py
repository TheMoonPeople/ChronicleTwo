import sys,json,struct,hashlib,numpy as np,collections
from mdt import *
base=sys.argv[1];TOL=20;PFX=__import__('os').path.basename(base)[:3]
B,E=load(base+'.mpk');P=parse_map(base+'.map');orig=bytes(B)
cache={}
def tris(n):
  if n not in cache: cache[n]=mesh_tris(B,E[n])
  return cache[n]
def xf(T,pc):
  pos=np.array([float(x) for x in pc.get('PIECE_POS','0,0,0').split(',')])
  r=float(pc.get('PIECE_ROT','0,0,0').split(',')[1]);s=np.array([float(x) for x in pc.get('PIECE_SCALE','1,1,1').split(',')])
  c,si=np.cos(r),np.sin(r);R=np.array([[c,0,-si],[0,1,0],[si,0,c]]);return (T*s)@R+pos
res=collections.defaultdict(list)
for part,pcs in P.items():
  mt=[xf(tris(pc['mds']),pc) for pc in pcs if pc['mds'].endswith('-m.mds') and pc['mds'] in E]
  M=np.concatenate(mt) if mt else np.zeros((0,3,3))
  for pc in pcs:
    if not pc['mds'].endswith('-a.mds') or not pc['mds'].startswith(PFX) or pc['mds'] not in E: continue
    A=xf(tris(pc['mds']),pc);lo,hi=A.reshape(-1,3).min(0)-20,A.reshape(-1,3).max(0)+20
    sel=M[((M.max(1)>=lo)&(M.min(1)<=hi)).all(1)] if len(M) else M
    res[pc['mds']].append([pt_tri_dist(np.array([t.mean(0)]+[0.6*t[k]+0.4*t.mean(0) for k in range(3)]),sel).max() if len(sel) else 1e9 for t in A])
KILL={};rem=0;fl=0;kept1=0;tot=0;log=[]
for n,L in res.items():
  T=tris(n);nr=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]);area=np.linalg.norm(nr,axis=1);ny=nr[:,1]/np.maximum(area,1e-9)
  d=np.min(np.minimum(np.array(L),1e9),axis=0);kill=(np.abs(ny)<0.6)&(d>TOL);tot+=len(T)
  ti=0;e=E[n];KILL[n]=kill.copy()
  for m in parse_mds(B,e[2],e[3]):
    tl=[];
    for gi,g in enumerate(m['groups']):
      for k in range(0,len(g['idx']),3): tl.append((gi,ti,g['idx'][k:k+3]));ti+=1
    keepset={t for _,t,_ in tl if not kill[t]}
    if tl and not keepset:  # never empty a piece: keep its smallest face
      keepset={min((t for _,t,_ in tl),key=lambda t:area[t])};kept1+=1
    newg=[]
    for gi,g in enumerate(m['groups']):
      k=[x for G,t,ix in tl if G==gi and t in keepset for x in ix]
      if k: newg.append((g['type'],g['mat'],k))
    for G,t,ix in tl:
      if t not in keepset: rem+=1;fl+=ny[t]>0.6;log.append(f"{n}\t{m['bone']}\t{t}\t{ny[t]:.3f}\t{d[t]:.1f}")
    blk=m['fo'];hdr=bytearray(orig[blk:blk+16]);struct.pack_into('<I',hdr,8,len(newg))
    new=bytes(hdr)+b''.join(struct.pack('<3I',t,len(k),mt)+struct.pack('<%dI'%len(k),*k) for t,mt,k in newg)
    assert len(new)<=m['fsz'] and newg;B[blk:blk+m['fsz']]=new+b'\0'*(m['fsz']-len(new))
  assert ti==len(T)
assert len(B)==len(orig)
json.dump({n:[int(i) for i in np.nonzero(KILL[n])[0]] for n in KILL},open(base+'_kill.json','w'));open(base+'_nowalls.mpk','wb').write(B);open(base+'_removed.tsv','w').write('\n'.join(log))
B2,E2=load(base+'_nowalls.mpk');after=sum(len(mesh_tris(B2,E2[n])) for n in res)
print(base,'tris',tot,'->',after,'removed',rem,'floors',fl,'pieces kept-1',kept1,'md5',hashlib.md5(B).hexdigest())
