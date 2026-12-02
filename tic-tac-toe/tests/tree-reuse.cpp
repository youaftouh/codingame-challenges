#define UNIT_TEST
#include "../experiments/legend-persistent.cpp"
#include <cassert>
int main(){
 initFast();Search s;s.tree.resize(7);
 s.tree[0].child=1;s.tree[0].count=2;
 s.tree[1].move=10;s.tree[1].child=3;s.tree[1].count=2;s.tree[2].move=20;
 s.tree[3].move=30;s.tree[3].child=5;s.tree[3].count=2;s.tree[4].move=40;
 s.tree[5].move=50;s.tree[5].solved=0;s.tree[6].move=60;s.tree[6].solved=1;
 assert(s.advance(10)&&s.rootIndex==1&&s.tree.size()==7);
 assert(s.advance(30)&&s.rootIndex==3&&s.tree.size()==7);
 assert(s.pick(0)==50);s.compact();
 assert(s.rootIndex==0&&s.tree.size()==3&&s.pick(0)==50);
 assert(s.advance(50)&&s.rootIndex==1);s.compact();assert(s.rootIndex==0&&s.tree.size()==1);
 assert(!s.advance(999)&&s.rootIndex==0&&s.tree.size()==1);
 cerr<<"Root reuse and compaction checks passed\n";
}
