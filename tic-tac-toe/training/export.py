"""Embed a trained NumPy value model in a standalone C++ experiment."""
import argparse,base64
from pathlib import Path
import numpy as np
p=argparse.ArgumentParser();p.add_argument('--model',default='/tmp/uttt-model.npz');p.add_argument('--output',default='tic-tac-toe/experiments/legend-learned.cpp');p.add_argument('--bias',type=float,default=2.0);a=p.parse_args()
d=np.load(a.model);scale=float(np.max(np.abs(d['w1']))/127);weights=np.clip(np.rint(d['w1']/scale),-127,127).astype(np.int8)
encoded=base64.b64encode(weights.tobytes()).decode();floats=lambda x:','.join(f'{float(v):.9g}f' if float(v)!=int(float(v)) else f'{int(float(v))}.0f' for v in x)
header=r'''
// A 199 -> 64 -> 1 side-to-move value model, trained on self-play.
float learnedValue(const State& s){
 static float weights[199][64];static bool ready=false;
 static const float bias[64]={BIASES};
 static const float output[64]={OUTPUT};
 if(!ready){
  const char* text="ENCODED";unsigned buffer=0;int used=0,index=0;
  for(const char* p=text;*p&&*p!='=';p++){
   int c=*p;int v=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'?62:63;
   buffer=(buffer<<6)|v;used+=6;
   if(used>=8){used-=8;int value=(buffer>>used)&255;if(value>=128)value-=256;weights[index/64][index%64]=value*SCALE;index++;}
  }
  ready=true;
 }
 int stones=0;for(int b=0;b<9;b++)stones+=counts[s.board[0][b]|s.board[1][b]];
 if(stones<8)return 0.5f;
 float acc[64];copy(bias,bias+64,acc);
 auto add=[&](int f){for(int j=0;j<64;j++)acc[j]+=weights[f][j];};
 for(int p=0;p<2;p++)for(int b=0;b<9;b++){
  unsigned mask=s.board[s.player^p][b];
  while(mask){int c=__builtin_ctz(mask);mask&=mask-1;add(p*81+b*9+c);}
  if(s.won[s.player^p]>>b&1)add(162+p*9+b);
 }
 for(int b=0;b<9;b++)if(s.closed>>b&1)add(180+b);
 add(189+(s.target<0?9:s.target));
 float value=OUTPUTBIAS;for(int j=0;j<64;j++)value+=max(0.f,acc[j])*output[j];
 return 1.f/(1.f+exp(-value));
}
'''.replace('BIASES',floats(d['b1'])).replace('OUTPUTBIAS',f'{float(d["b2"][0]):.9g}f').replace('OUTPUT',floats(d['w2'])).replace('ENCODED',encoded).replace('SCALE',f'{scale:.9g}f')
s=Path('tic-tac-toe/experiments/legend-fast2.cpp').read_text();where=s.index('int encode(');s=s[:where]+header+s[where:]
s=s.replace('tree.push_back(node);','''if(depth<=3 && node.solved<0){State next=s;next.play(list[i]);node.prior+=BIAS*(0.5f-learnedValue(next));}
                        tree.push_back(node);'''.replace('BIAS',f'{a.bias:.3f}f'))
Path(a.output).write_text(s)
print('source characters',len(s),'quantization scale',scale)
