# 0.0.0.35a: put back removed walls that hold the player over the void (no floor within 120 below, 25 beyond the wall).
import sys,json,numpy as np
from mdt import *
base=sys.argv[1];PFX='d01'
B,E=load(base+'.mpk');P=parse_map(base+'.map');K=json.load(open(base+'_kill.json'))
def xf(T,pc):
  pos=np.array([float(x) for x in pc.get('PIECE_POS','0,0,0').split(',')])
  r=float(pc.get('PIECE_ROT','0,0,0').split(',')[1]);s=np.array([float(x) for x in pc.get('PIECE_SCALE','1,1,1').split(',')])
  c,si=np.cos(r),np.sin(r);R=np.array([[c,0,-si],[0,1,0],[si,0,c]]);return (T*s)@R+pos
cache={}
def tris(n):
  if n not in cache: cache[n]=mesh_tris(B,E[n])
  return cache[n]
inst=[];floors=[]
for part,pcs in P.items():
  for pc in pcs:
    n=pc['mds']
    if not n.endswith('-a.mds') or n not in E: continue
    W=xf(tris(n),pc);inst.append((n,W))
    kl=set(K.get(n,[]))
    nr=np.cross(W[:,1]-W[:,0],W[:,2]-W[:,0]);ny=nr[:,1]/(np.linalg.norm(nr,axis=1)+1e-9)
    floors+= [W[i] for i in range(len(W)) if ny[i]>0.6 and i not in kl]
F=np.array(floors)
def floor_below(p):
  a,b,c=F[:,0],F[:,1],F[:,2]
  def cr(u,v): return (u[:,0]-p[0])*(v[:,2]-p[2])-(u[:,2]-p[2])*(v[:,0]-p[0])
  s1,s2,s3=cr(a,b),cr(b,c),cr(c,a)
  ins=((s1>=0)&(s2>=0)&(s3>=0))|((s1<=0)&(s2<=0)&(s3<=0))
  ys=F[ins][:,:,1].mean(1)
  return np.any((ys<=p[1]+40)&(ys>=p[1]-120))
back={}
for n,W in inst:
  for i in K.get(n,[]):
    t=W[i];nr=np.cross(t[1]-t[0],t[2]-t[0]);nr[1]=0;L=np.linalg.norm(nr)
    if L<1e-6: continue
    nr/=L;c=t.mean(0);c[1]=t[:,1].min()+5
    if not (floor_below(c+nr*25) and floor_below(c-nr*25)): back.setdefault(n,set()).add(i)
tot=0
for n,s in back.items(): K[n]=[i for i in K[n] if i not in s];tot+=len(s)
json.dump(K,open(base+'_kill.json','w'))
print(base,'restored',tot,'in',len(back),'models',sorted(back)[:40])
