#pragma once
#include <vector>
#include <stdexcept>
class Board {
    int side, player=1, filled=0, outcome=0;
    std::vector<int> cells;
    bool inside(int r,int c) const {return r>=0 && c>=0 && r<side && c<side;}
public:
    explicit Board(int n):side(n) {
        if(n<10 || n>20) throw std::invalid_argument("size");
        cells.resize(n*n);
    }
    int size() const {return side;}
    int turn() const {return player;}
    int result() const {return outcome;} // 0 ongoing, 1 X, 2 O, 3 draw
    int at(int r,int c) const {return inside(r,c)?cells[r*side+c]:-1;}
    bool move(int r,int c) {
        if(outcome || at(r,c)!=0) return false;
        cells[r*side+c]=player; ++filled;
        const int dirs[][2]={{0,1},{1,0},{1,1},{1,-1}};
        for(auto &dir:dirs) {
            int length=1;
            for(int sign:{-1,1}) {
                int dr=sign*dir[0],dc=sign*dir[1];
                for(int y=r+dr,x=c+dc;at(y,x)==player;y+=dr,x+=dc) ++length;
            }
            if(length>=5) {outcome=player; return true;}
        }
        if(filled==side*side) outcome=3; else player=3-player;
        return true;
    }
};
