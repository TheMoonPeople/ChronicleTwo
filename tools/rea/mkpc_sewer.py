import json,struct,sys,os,numpy as np,base64
from mdt import *
fl=sys.argv[1]; B,E=load(fl+'.mpk'); K=json.load(open(fl+'_kill.json'))
src=f'../conv/map/d/d01/{fl[3:]}/{fl}.mpk/{fl}_0.pcp'; out=f'../pack/sewer_nowalls/map/d/d01/{fl[3:]}/{fl}.mpk/{fl}_0.pcp'
os.makedirs(out,exist_ok=True); tot=rem=0; files=0
for n,kl in K.items():
  kill=set(kl); base=n[:-4]; g=json.load(open(f'{src}/{base}.gltf')); gj=json.load(open(f'{src}/{base}.game.json'))
  binp=open(f'{src}/{base}.gltf.bin','rb').read()
  meshes=parse_mds(B,E[n][2],E[n][3]); ti=0
  frames=gj['frames']; nodes=g['nodes']
  # gltf mesh per mdt index: node order matches frames
  mdt2mesh={fr['mdt']:nodes[i]['mesh'] for i,fr in enumerate(frames) if fr['mdt'] is not None}
  newidx={}
  for mi,m in enumerate(meshes):
    gm=g['meshes'][mdt2mesh[mi]]; meta=gj['meshes'][mi]['primitives']
    assert len(gm['primitives'])==len(m['groups'])==len(meta)
    per=[]
    for gi,grp in enumerate(m['groups']):
      assert grp['type']==0x213 and meta[gi]['source_vertices']==grp['idx'],(n,mi,gi,hex(grp['type']))
      nt=len(grp['idx'])//3; per.append([(ti+k) for k in range(nt)]); ti+=nt
    allt=[t for p in per for t in p]; keep={t for t in allt if t not in kill}
    if allt and not keep:
      T=mesh_tris(B,E[n]); ar=np.linalg.norm(np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]),axis=1); keep={min(allt,key=lambda t:ar[t])}
    for gi,p in enumerate(per):
      tot+=len(p); k=[c for j,t in enumerate(p) if t in keep for c in (3*j,3*j+1,3*j+2)]; rem+=len(p)-len(k)//3
      if len(k)<len(p)*3: newidx[(mdt2mesh[mi],gi)]=k if k else [0,0,0]
  assert ti==len(mesh_tris(B,E[n])),n
  if not newidx: continue
  blob=bytearray(binp)
  for (me,gi),k in newidx.items():
    while len(blob)%4: blob.append(0)
    off=len(blob); blob+=struct.pack('<%dI'%len(k),*k)
    g['bufferViews'].append({'buffer':0,'byteOffset':off,'byteLength':4*len(k),'target':34963})
    g['accessors'].append({'bufferView':len(g['bufferViews'])-1,'componentType':5125,'count':len(k),'type':'SCALAR'})
    g['meshes'][me]['primitives'][gi]['indices']=len(g['accessors'])-1
  g['buffers'][0]['byteLength']=len(blob)
  open(f'{out}/{base}.gltf','w').write(json.dumps(g,separators=(',',':'))); open(f'{out}/{base}.gltf.bin','wb').write(blob); files+=1
print(fl,'tris',tot,'removed',rem,'models overridden',files)
