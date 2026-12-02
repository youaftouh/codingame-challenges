#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>
using namespace std;
static bool wins[512];
static float exploreTable[65536];
static float invVisits[1048576],invSqrtVisits[1048576];
static uint16_t finish[512][512];
static uint8_t bits[512][9],counts[512];
static uint32_t rng=712367821;
uint32_t random32(){rng^=rng<<13;rng^=rng>>17;return rng^=rng<<5;}
void init(){for(int m=0;m<512;m++)for(int line:{7,56,448,73,146,292,273,84})if((m&line)==line)wins[m]=true;}
void initFast(){
 init();
 for(int n=0;n<65536;n++)exploreTable[n]=0.55f*sqrt(log(double(n+1)));
 for(int n=1;n<1048576;n++){invVisits[n]=1.f/n;invSqrtVisits[n]=1.f/sqrt(float(n));}
 for(int m=0;m<512;m++)for(int c=0;c<9;c++)if(m>>c&1)bits[m][counts[m]++]=c;
 for(int a=0;a<512;a++)for(int b=0;b<512;b++)if(!(a&b)){
  unsigned empty=511^(a|b);while(empty){int c=__builtin_ctz(empty);empty&=empty-1;if(wins[a|(1<<c)])finish[a][b]|=1<<c;}
 }
}
struct State {
    uint16_t board[2][9]{}; uint16_t won[2]{},closed=0;
    int target=-1,player=0;
    int moves(int* out) const {
        int n=0;
        for(int b=target<0?0:target, end=target<0?9:target+1;b<end;b++) if(!(closed>>b&1)) {
            unsigned mask=511^(board[0][b]|board[1][b]);
            while(mask){int c=__builtin_ctz(mask);mask&=mask-1;out[n++]=b*9+c;}
        }
        return n;
    }
    void play(int move){
        int b=move/9,c=move%9;board[player][b]|=1<<c;
        if(wins[board[player][b]]){won[player]|=1<<b;closed|=1<<b;}
        else if((board[0][b]|board[1][b])==511)closed|=1<<b;
        target=(closed>>c&1)?-1:c;player^=1;
    }
    int result() const {
        if(wins[won[0]])return 0;
        if(wins[won[1]])return 1;
        if(closed!=511)return -1;
        int a=__builtin_popcount(won[0]),b=__builtin_popcount(won[1]);
        return a==b?2:(a>b?0:1);
    }
};

// A 199 -> 64 -> 1 side-to-move value model, trained on self-play.
float learnedValue(const State& s){
 static float weights[199][64];static bool ready=false;
 static const float bias[64]={0.0460317023f,0.0293855388f,0.00651393272f,0.0388857722f,-0.0697642863f,0.00925331656f,0.0270301718f,0.0364368446f,0.00860983878f,0.0290615708f,-0.0107635111f,-0.0466746651f,0.0374984257f,0.0376020223f,-0.0113175539f,-0.0189472679f,0.0309783313f,0.0100284349f,0.0492442884f,-0.00698367832f,-0.000233532337f,0.0357168056f,-0.0331163518f,0.0537616126f,0.02478626f,-0.0428970419f,0.0698081404f,0.0499343947f,-0.00603887578f,0.068866469f,0.0619499683f,0.0310874134f,0.013195999f,0.0746253356f,-0.0439927951f,0.0472700335f,0.0165716968f,-0.0102651622f,0.0159801599f,-0.0170553867f,0.0412852466f,0.0301307943f,-0.0490971655f,0.0109063601f,0.0430381298f,-0.00846884307f,0.058317408f,-0.0302374139f,-0.0311345719f,0.0555775613f,0.0318196565f,0.0440957211f,0.0307191107f,0.0590782948f,-0.0102094114f,-0.0274354462f,0.0209798533f,-0.00425509457f,-0.00874928106f,0.0842858627f,-0.00160744844f,-0.0171466861f,0.0493835583f,0.0282394011f};
 static const float output[64]={-0.146617815f,0.0901152939f,-0.0806237161f,-0.0788204223f,-0.0445197076f,-0.0833162814f,0.0959596485f,-0.0979125425f,-0.104956038f,-0.0647400394f,-0.0973649025f,0.0139338216f,0.080340974f,0.0635104328f,-0.0933745354f,0.116359785f,0.0947263539f,-0.0835869908f,0.109188035f,0.103406608f,-0.12807031f,-0.121736653f,-0.0101521425f,0.179130495f,0.0624205992f,-0.0797042325f,0.0737490207f,-0.0882969722f,0.0799252316f,0.149488896f,0.0758401006f,-0.133098722f,-0.133164153f,0.10068021f,-0.0316644683f,0.125941887f,0.0860898644f,0.0461791903f,-0.119875684f,-0.059038803f,0.130790696f,0.0552688055f,0.0364850499f,-0.0496598445f,-0.13211289f,-0.0938894823f,0.100930154f,0.0154124526f,0.0786593556f,0.0681625605f,0.071262911f,0.0938506946f,-0.0895457119f,0.0889080986f,-0.114407018f,-0.0087294057f,-0.109203473f,-0.101099901f,0.0117153702f,0.137137979f,-0.0144194039f,-0.0570035353f,0.058804296f,-0.105206735f};
 if(!ready){
  const char* text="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";unsigned buffer=0;int used=0,index=0;
  for(const char* p=text;*p&&*p!='=';p++){
   int c=*p;int v=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'?62:63;
   buffer=(buffer<<6)|v;used+=6;
   if(used>=8){used-=8;int value=(buffer>>used)&255;if(value>=128)value-=256;weights[index/64][index%64]=value*0.00420675054f;index++;}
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
 float value=0.017278716f;for(int j=0;j<64;j++)value+=max(0.f,acc[j])*output[j];
 return 1.f/(1.f+exp(-value));
}
int encode(int r,int c){return (r/3*3+c/3)*9+r%3*3+c%3;}
pair<int,int> decode(int m){int b=m/9,c=m%9;return {b/3*3+c/3,b%3*3+c%3};}
struct Node {int child=0,count=0,visits=0,move=-1;float value=0,prior=0;int solved=-1;};
struct Search {
    vector<Node> tree;
    Search(){tree.reserve(1600000);tree.push_back({});}
    void reset(){tree.clear();tree.push_back({});}
    bool advance(int move){
        for(int i=0;i<tree[0].count;i++){
            int k=tree[0].child+i;
            if(tree[k].move==move){
                // Compact the surviving subtree to reclaim siblings and old ancestors.
                vector<Node> old;old.swap(tree);tree.reserve(1600000);tree.push_back(old[k]);
                vector<int> source{k};
                for(size_t j=0;j<source.size();j++){
                    Node n=old[source[j]];
                    if(n.count){tree[j].child=tree.size();for(int z=0;z<n.count;z++){source.push_back(n.child+z);tree.push_back(old[n.child+z]);}}
                }
                return true;
            }
        }
        reset();return false;
    }
    int rollout(State s){
        while(s.result()<0){
            int p=s.player,open=511^s.closed;
            int b=s.target;
            if(b<0){
                // Take an available macro win before sampling a board.
                unsigned macro=finish[s.won[p]][s.won[p^1]]&open;
                while(macro){int t=__builtin_ctz(macro);macro&=macro-1;
                    unsigned f=finish[s.board[p][t]][s.board[p^1][t]];
                    if(f){s.play(t*9+bits[f][random32()%counts[f]]);b=-2;break;}
                }
                if(b==-2)continue;
                b=bits[open][random32()%counts[open]];
            }
            unsigned mask=finish[s.board[p][b]][s.board[p^1][b]];
            if(!mask)mask=finish[s.board[p^1][b]][s.board[p][b]];
            if(!mask)mask=511^(s.board[0][b]|s.board[1][b]);
            s.play(b*9+bits[mask][random32()%counts[mask]]);
        }
        return s.result();
    }
    void solve(int at,int player){
        Node& node=tree[at];if(!node.count)return;
        bool all=true,draw=false;
        for(int i=0;i<node.count;i++){
            int solved=tree[node.child+i].solved;
            if(solved==player){node.solved=player;return;}
            all&=solved>=0;draw|=solved==2;
        }
        if(all)node.solved=draw?2:(player^1);
    }
    int choose(State root,int milliseconds){
        auto end=chrono::steady_clock::now()+chrono::milliseconds(milliseconds);
        int iterations=0;
        do {
            State s=root;int at=0,path[82],depth=0;path[depth++]=0;
            while(s.result()<0 && tree[at].solved<0){
                if(!tree[at].count){
                    int list[81],n=s.moves(list);
                    if(tree.size()+n>1500000)break;
                    tree[at].child=tree.size();tree[at].count=n;
                    for(int i=n-1;i>0;i--)swap(list[i],list[random32()%(i+1)]);
                    for(int i=0;i<n;i++){Node node;node.move=list[i];
                        int b=list[i]/9,c=list[i]%9,p=s.player;
                        node.prior=0.05f;
                        bool take=wins[s.board[p][b]|(1<<c)];
                        if(take)node.prior+=0.30f;
                        if(finish[s.board[p^1][b]][s.board[p][b]]>>c&1)node.prior+=0.10f;
                        if((s.closed>>c&1)||(take&&b==c))node.prior-=0.15f;
                        else if(finish[s.board[p^1][c]][s.board[p][c]])node.prior-=0.25f;
                        if(c==4)node.prior+=0.03f;
                        if((take&&wins[s.won[p]|(1<<b)]) || (s.closed|(1<<b))==511){
                            State next=s;next.play(list[i]);node.solved=next.result();
                        }
                        if(depth<=3 && node.solved<0){State next=s;next.play(list[i]);node.prior+=1.000f*(0.5f-learnedValue(next));}
                        tree.push_back(node);}
                }
                solve(at,s.player);if(tree[at].solved>=0)break;
                int best=-1;double score=-1e30;
                double explore=tree[at].visits<65536?exploreTable[tree[at].visits]:0.55*sqrt(log(double(tree[at].visits+1)));
                for(int i=0;i<tree[at].count;i++){
                    int k=tree[at].child+i;const Node& c=tree[k];
                    if(c.solved>=0)continue;
                    double u=1e20;
                    if(c.visits)u=c.visits<1048576?c.value+explore*invSqrtVisits[c.visits]:c.value+explore/sqrt(double(c.visits));
                    if(c.visits)u+=c.prior*(c.visits+1<1048576?invSqrtVisits[c.visits+1]:1/sqrt(double(c.visits+1)));
                    if(u>score){score=u;best=k;}
                }
                if(best<0){solve(at,s.player);break;}
                at=best;s.play(tree[at].move);path[depth++]=at;
                if(tree[at].visits==0)break;
            }
            int terminal=s.result();
            if(terminal>=0)tree[at].solved=terminal;
            int outcome=tree[at].solved>=0?tree[at].solved:rollout(s);
            if(tree[at].solved>=0){
                for(int i=depth-2;i>=0;i--){solve(path[i],root.player^(i&1));if(tree[path[i]].solved<0)break;}
            }
            // Each child stores utility for the player who selected that move.
            for(int i=0;i<depth;i++){
                Node& node=tree[path[i]];node.visits++;
                int mover=root.player^((i+1)&1);
                float reward=outcome==2?0.5f:(outcome==mover?1.f:0.f);
                node.value+=(reward-node.value)*(node.visits<1048576?invVisits[node.visits]:1.f/node.visits);
            }
            iterations++;
        }while(tree[0].solved<0 && ((iterations&31)||chrono::steady_clock::now()<end));
        int best=-1,visits=-1;
        for(int i=0;i<tree[0].count;i++){int k=tree[0].child+i;if(tree[k].solved==root.player){best=tree[k].move;break;}if(tree[k].solved==(root.player^1))continue;if(tree[k].visits>visits){visits=tree[k].visits;best=tree[k].move;}}
        if(best<0 && tree[0].count)best=tree[tree[0].child].move;
        cerr<<"simulations="<<iterations<<" nodes="<<tree.size()<<'\n';
        return best;
    }
};
#ifndef UNIT_TEST
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);initFast();State state;Search search;bool first=true;
    int r,c;
    while(cin>>r>>c){
        if(r>=0){int m=encode(r,c);state.play(m);search.advance(m);}
        int n;cin>>n;vector<int> legal;
        for(int i=0;i<n;i++){int a,b;cin>>a>>b;legal.push_back(encode(a,b));}
        int m=search.choose(state,first?850:85);first=false;
        if(find(legal.begin(),legal.end(),m)==legal.end())m=legal[0];
        auto rc=decode(m);cout<<rc.first<<' '<<rc.second<<endl;
        state.play(m);search.advance(m);
    }
}
#endif
