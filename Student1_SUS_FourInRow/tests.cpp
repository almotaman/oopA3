#include "SUS.h"
#include "FourInRow.h"
#include <cassert>
using namespace bgf;
using M = Move<char>;

struct Res { int a = 0, b = 0, d = 0; };

// Play a full game headlessly using the engine; returns winner index (0/1) or -1 draw
template <class B>
int play(std::shared_ptr<B> board, std::shared_ptr<Player<char>> p1, std::shared_ptr<Player<char>> p2) {
    GameEngine<char> e(board, { p1, p2 });
    int guard = 0;
    while (e.get_status() == GameStatus::IN_PROGRESS && guard++ < 100) {
        if (!e.step_ai()) { std::cout << "step_ai failed\n"; return -2; }
    }
    if (e.get_status() == GameStatus::DRAW) return -1;
    return e.get_status_message().find(p1->get_name()) == 0 ? 0 : 1;
}

int main() {
    // ---- SUS unit tests ----
    {
        SUS_Board b;
        assert(b.update_board(M(0,0,'S')));
        assert(!b.update_board(M(0,0,'U')));          // occupied
        assert(!b.update_board(M(3,0,'S')));          // out of bounds
        assert(!b.update_board(M(1,1,'X')));          // bad letter
        assert(b.update_board(M(0,1,'U')));
        assert(b.get_score('S')==0);
        assert(b.update_board(M(0,2,'S')));           // S U S across top, S scores
        assert(b.get_score('S')==1 && b.get_score('U')==0);
        b.undo_move(M(0,2,'S'));
        assert(b.get_score('S')==0 && b.get_n_moves()==2);
        // U in the middle completing two lines at once
        SUS_Board c;
        c.update_board(M(0,0,'S')); c.update_board(M(2,2,'S'));
        c.update_board(M(0,2,'S')); c.update_board(M(2,0,'S'));
        assert(c.get_score('S')==0);
        c.update_board(M(1,1,'U'));                   // both diagonals
        assert(c.get_score('U')==2);
        c.undo_move(M(1,1,'U'));
        assert(c.get_score('U')==0);
        std::cout << "SUS unit tests passed\n";
    }
    // ---- Four-in-a-row unit tests ----
    {
        FourInRow_Board b;
        for (int i = 0; i < 6; ++i) assert(b.update_board(M(0,0,'X')));
        assert(!b.update_board(M(0,0,'X')));          // column full
        assert(b.get_cell(5,0)=='X' && b.get_cell(0,0)=='X');
        assert(!b.update_board(M(0,7,'X')) && !b.update_board(M(0,-1,'X')));
        FourInRow_Board v; Player<char> px("x",'X',PlayerType::HUMAN);
        for (int i=0;i<3;++i) v.update_board(M(0,2,'X'));
        assert(!v.is_win(px)); v.update_board(M(0,2,'X')); assert(v.is_win(px));
        FourInRow_Board d;                              // diagonal
        d.update_board(M(0,0,'X'));
        d.update_board(M(0,1,'O')); d.update_board(M(0,1,'X'));
        d.update_board(M(0,2,'O')); d.update_board(M(0,2,'O')); d.update_board(M(0,2,'X'));
        d.update_board(M(0,3,'O')); d.update_board(M(0,3,'O')); d.update_board(M(0,3,'O')); d.update_board(M(0,3,'X'));
        assert(d.is_win(px));
        d.undo_move(M(0,3,'X')); assert(!d.is_win(px) && d.get_n_moves()==9);
        std::cout << "Four-in-a-row unit tests passed\n";
    }
    // ---- Simulations ----
    const int N = 40;
    for (int t = 0; t < 2; ++t) {
        Res r;
        for (int i = 0; i < N; ++i) {
            auto b = std::make_shared<SUS_Board>();
            std::shared_ptr<Player<char>> ai = std::make_shared<SUS_AIPlayer>("AI", t==0?'S':'U');
            std::shared_ptr<Player<char>> rnd = std::make_shared<RandomPlayer<char>>("RND", t==0?'U':'S');
            int w = (i%2==0) ? play(b, ai, rnd) : play(b, rnd, ai);
            bool aiwon = (w == (i%2==0 ? 0 : 1));
            if (w==-1) r.d++; else if (aiwon) r.a++; else r.b++;
        }
        std::cout << "SUS AI(" << (t==0?'S':'U') << ") vs Random: AI wins " << r.a << ", Random wins " << r.b << ", draws " << r.d << "\n";
    }
    {
        Res r;
        for (int i = 0; i < 20; ++i) {
            auto b = std::make_shared<FourInRow_Board>();
            std::shared_ptr<Player<char>> ai = std::make_shared<FourInRow_AIPlayer>("AI", i%2==0?'X':'O');
            std::shared_ptr<Player<char>> rnd = std::make_shared<RandomPlayer<char>>("RND", i%2==0?'O':'X');
            int w = (i%2==0) ? play(b, ai, rnd) : play(b, rnd, ai);
            bool aiwon = (w == (i%2==0 ? 0 : 1));
            if (w==-1) r.d++; else if (aiwon) r.a++; else r.b++;
        }
        std::cout << "Four-in-a-row AI vs Random (20 games): AI wins " << r.a << ", Random wins " << r.b << ", draws " << r.d << "\n";
    }
    // AI vs AI
    {
        auto b = std::make_shared<FourInRow_Board>();
        int w = play(b, std::make_shared<FourInRow_AIPlayer>("A",'X'), std::make_shared<FourInRow_AIPlayer>("B",'O'));
        std::cout << "Four AI vs AI result: " << w << "\n";
    }
    return 0;
}
