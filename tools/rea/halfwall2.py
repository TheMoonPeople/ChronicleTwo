import json,sys,numpy as np
from mdt import load,mesh_tris
fl=sys.argv[1];B,E=load(fl+'.mpk');K=json.load(open(fl+'_kill.json'))
R=lambda v:tuple(np.round(v,1))
def nrm(t):
  n=np.cross(t[1]-t[0],t[2]-t[0]);return n/(np.linalg.norm(n)+1e-9)
add=0
for n,kl in K.items():
  T=mesh_tris(B,E[n]);kill=set(kl)
  while True:
    rem=[T[i] for i in kill if abs(nrm(T[i])[1])<0.6]
    ex=set()
    for i,t in enumerate(T):
      if i in kill: continue
      nt=nrm(t)
      if abs(nt[1])>=0.6: continue
      tv=set(map(R,t))
      for r in rem:
        # 0.0.0.35a: >=2 (not ==2) so duplicate/back faces sharing all 3 corners go too
        if len(tv&set(map(R,r)))>=2 and abs(abs(np.dot(nt,nrm(r)))-1)<1e-3:
          ex.add(i);break
    if not ex: break
    kill|=ex;add+=len(ex)
  K[n]=sorted(kill)
json.dump(K,open(fl+'_kill.json','w'))
print(fl,'halfwall2 extra',add,'total kill',sum(len(v) for v in K.values()))
