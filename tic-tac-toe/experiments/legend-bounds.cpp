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
int encode(int r,int c){return (r/3*3+c/3)*9+r%3*3+c%3;}
pair<int,int> decode(int m){int b=m/9,c=m%9;return {b/3*3+c/3,b%3*3+c%3};}
struct Node {int child=0,count=0,visits=0,move=-1;float value=0,prior=0;int solved=-1;uint8_t lower=0,upper=2;};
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
    bool solve(int at,int player){
        Node& node=tree[at];if(!node.count)return false;
        int lower=0,upper=0;
        for(int i=0;i<node.count;i++){
            const Node& c=tree[node.child+i];
            lower=max(lower,2-int(c.upper));upper=max(upper,2-int(c.lower));
        }
        bool changed=lower!=node.lower||upper!=node.upper;
        node.lower=lower;node.upper=upper;
        if(lower==upper)node.solved=lower==1?2:(lower==2?player:(player^1));
        return changed;
    }
    int pick(int player) const {
        int best=-1,visits=-1,draw=-1,loss=-1;float resistance=-1;
        for(int i=0;i<tree[0].count;i++){
            int k=tree[0].child+i;const Node& c=tree[k];
            if(c.solved==player)return c.move;
            if(c.solved==2){if(draw<0||c.visits>tree[draw].visits)draw=k;continue;}
            if(c.solved==(player^1)){if(c.value>resistance){resistance=c.value;loss=k;}continue;}
            if(c.visits>visits){visits=c.visits;best=k;}
        }
        if(draw>=0&&(tree[0].solved==2||best<0||tree[best].value<=0.5f))best=draw;
        if(best<0)best=loss;
        return best<0?-1:tree[best].move;
    }
    int choose(State root,int milliseconds){
        auto end=chrono::steady_clock::now()+chrono::milliseconds(milliseconds);
        int iterations=0;
        do {
            bool boundsDirty=false;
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
                            State next=s;next.play(list[i]);node.solved=next.result();if(node.solved>=0)node.lower=node.upper=node.solved==2?1:(node.solved==next.player?2:0);
                        }
                        tree.push_back(node);}
                    boundsDirty|=solve(at,s.player);if(tree[at].solved>=0)break;
                }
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
            if(terminal>=0){tree[at].solved=terminal;tree[at].lower=tree[at].upper=terminal==2?1:(terminal==s.player?2:0);boundsDirty=true;}
            int outcome=tree[at].solved>=0?tree[at].solved:rollout(s);
            if(tree[at].solved>=0||boundsDirty){
                for(int i=depth-1;i>=0;i--)solve(path[i],root.player^(i&1));
            }
            // Each child stores utility for the player who selected that move.
            for(int i=0;i<depth;i++){
                Node& node=tree[path[i]];node.visits++;
                int mover=root.player^((i+1)&1);
                float reward=outcome==2?0.5f:(outcome==mover?1.f:0.f);
                reward=max(1.f-node.upper*0.5f,min(1.f-node.lower*0.5f,reward));
                node.value+=(reward-node.value)*(node.visits<1048576?invVisits[node.visits]:1.f/node.visits);
            }
            iterations++;
        }while(tree[0].solved<0 && ((iterations&31)||chrono::steady_clock::now()<end));
        int best=pick(root.player);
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
