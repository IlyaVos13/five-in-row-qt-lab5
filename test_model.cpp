#include "model.h"
#include <cassert>
int main() {
    for(int n:{9,21}) {try {Board b(n); assert(false);} catch(const std::invalid_argument &) {}}
    for(auto d:std::vector<std::pair<int,int>>{{0,1},{1,0},{1,1},{1,-1}}) {
        Board b(10); assert(!b.move(-1,4));
        for(int i=0;i<5;i++) {
            assert(b.move(2+i*d.first,5+i*d.second));
            assert(!b.move(2+i*d.first,5+i*d.second));
            if(i<4) assert(b.move(9,i));
        }
        assert(b.result()==1 && !b.move(0,0));
    }
    Board draw(20);
    std::vector<std::pair<int,int>> moves[2];
    for(int r=0;r<20;r++) for(int c=0;c<20;c++) moves[(r+c/2)%2].push_back({r,c});
    for(int i=0;i<400;i++) {auto p=moves[i%2][i/2]; assert(draw.move(p.first,p.second));}
    assert(draw.result()==3);
}
