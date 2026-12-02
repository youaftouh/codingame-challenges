"""Train a small side-to-move value net on recorded self-play, with D4 augmentation."""
import argparse, json
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser();p.add_argument('--epochs',type=int,default=24);p.add_argument('--output',default='/tmp/uttt-model.npz');a=p.parse_args()
rng=np.random.default_rng(20261113)
dtype=np.dtype([('bits','<u8',(4,)),('label','<f4')])
def load(paths):
 d=np.concatenate([np.fromfile(path,dtype=dtype) for path in paths]);x=np.unpackbits(d['bits'].copy().view(np.uint8).reshape(-1,32),axis=1,bitorder='little')[:,:199].astype(np.float32);return x,d['label'].copy()
x,y=load([f'/tmp/uttt-data-{i}.bin' for i in [1,2,3]]);vx,vy=load(['/tmp/uttt-data-4.bin'])
def transform(cell,sym):
 r,c=divmod(cell,3)
 if sym>=4:c=2-c
 for _ in range(sym%4):r,c=c,2-r
 return r*3+c
permutations=[]
for sym in range(8):
 perm=[]
 for f in range(199):
  if f<162:
   side=f//81;b,c=divmod(f%81,9);j=side*81+transform(b,sym)*9+transform(c,sym)
  elif f<189:j=(f//9)*9+transform(f%9,sym)
  elif f<198:j=189+transform(f-189,sym)
  else:j=f
  perm.append(j)
 permutations.append(np.argsort(perm))
params=[rng.normal(0,.10,(199,64)).astype(np.float32),np.zeros(64,np.float32),rng.normal(0,.05,64).astype(np.float32),np.zeros(1,np.float32)]
m=[np.zeros_like(v) for v in params];v=[np.zeros_like(v) for v in params];step=0;best=float('inf');history=[]
def sigmoid(t):return 1/(1+np.exp(-np.clip(t,-20,20)))
def predict(x):return sigmoid(np.maximum(x@params[0]+params[1],0)@params[2]+params[3][0])
print('train',len(y),'validation',len(vy),flush=True)
for epoch in range(a.epochs):
 order=rng.permutation(len(y));lr=.002*(.95**epoch)
 for start in range(0,len(y),512):
  ix=order[start:start+512];xb=x[ix][:,permutations[rng.integers(8)]];yb=y[ix]
  z=xb@params[0]+params[1];h=np.maximum(z,0);pr=sigmoid(h@params[2]+params[3][0]);g=(pr-yb)/len(ix)
  dh=g[:,None]*params[2][None,:]*(z>0)
  grads=[xb.T@dh+1e-5*params[0],dh.sum(0),h.T@g+1e-5*params[2],np.array([g.sum()],np.float32)]
  step+=1
  for j in range(4):
   m[j]=.9*m[j]+.1*grads[j];v[j]=.999*v[j]+.001*grads[j]*grads[j]
   params[j]-=lr*(m[j]/(1-.9**step))/(np.sqrt(v[j]/(1-.999**step))+1e-8)
 pr=predict(vx);loss=float(-np.mean(vy*np.log(pr+1e-7)+(1-vy)*np.log(1-pr+1e-7)))
 history.append({'epoch':epoch+1,'validation_loss':loss});print(epoch+1,loss,flush=True)
 if loss<best:
  best=loss;np.savez(a.output,w1=params[0],b1=params[1],w2=params[2],b2=params[3])
Path(a.output+'.json').write_text(json.dumps({'training_samples':len(y),'validation_samples':len(vy),'history':history,'seed':20261113},indent=2)+'\n')
