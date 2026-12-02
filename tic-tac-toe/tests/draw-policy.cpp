#define UNIT_TEST
#include "../experiments/legend-bounds.cpp"
#include <cassert>
int main(){
 initFast();Search s;s.tree.resize(3);s.tree[0].child=1;s.tree[0].count=2;
 auto& a=s.tree[1];auto& b=s.tree[2];a.move=10;b.move=20;
 a.solved=2;a.lower=a.upper=1;a.value=.5;a.visits=2;
 b.value=.3;b.visits=100;
 assert(s.pick(0)==10);b.value=.7;assert(s.pick(0)==20);
 s.tree[0].solved=2;assert(s.pick(0)==10);s.tree[0].solved=-1;
 b.lower=1;b.upper=2;s.solve(0,0);
 assert(s.tree[0].lower==1&&s.tree[0].upper==1&&s.tree[0].solved==2);
 assert(s.pick(0)==10);
 a.solved=0;a.lower=a.upper=0;s.solve(0,0);
 assert(s.tree[0].lower==2&&s.tree[0].upper==2&&s.tree[0].solved==0);
 assert(s.pick(0)==10);
 cerr<<"Draw selection and bound propagation checks passed\n";
}
