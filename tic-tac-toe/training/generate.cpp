#define UNIT_TEST
#include "selfplay-search.hpp"
#include <fstream>
#include <cassert>
struct Sample{uint64_t features[4]{};int player;};
Sample features(const State& s){
 Sample f;f.player=s.player;
 auto set=[&](int i){f.features[i/64]|=1ULL<<(i%64);};
 for(int p=0;p<2;p++)for(int b=0;b<9;b++){
  unsigned mask=s.board[s.player^p][b];
  while(mask){int c=__builtin_ctz(mask);mask&=mask-1;set(p*81+b*9+c);}
  if(s.won[s.player^p]>>b&1)set(162+p*9+b);
 }
 for(int b=0;b<9;b++)if(s.closed>>b&1)set(180+b);
 set(189+(s.target<0?9:s.target));return f;
}
int main(int argc,char**argv){
 assert(argc==4);initFast();rng=stoul(argv[1]);int games=stoi(argv[2]);ofstream out(argv[3],ios::binary);
 for(int game=0;game<games;game++){
  State s;Search bots[2];s.play(40);vector<Sample> samples;
  int turn=1;
  while(s.result()<0){
   if(turn>=8)samples.push_back(features(s));
   int m=bots[s.player].choose(s,512);int legal[81],n=s.moves(legal);assert(find(legal,legal+n,m)!=legal+n);
   s.play(m);bots[0].advance(m);bots[1].advance(m);turn++;
  }
  int result=s.result();
  for(auto& f:samples){float label=result==2?0.5f:(result==f.player?1.f:0.f);out.write((char*)f.features,32);out.write((char*)&label,4);}
  if(game%100==99)cerr<<"games="<<game+1<<'\n';
 }
}
