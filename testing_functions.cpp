#include "board.cpp"
#include <chrono>
using namespace std;

int main(){
    cout << "calculating magics\n";
    //find_all_sq_magics();

    load_all_tables();

    //FEN for some tests "r1bqk2r/pppp1ppp/2n5/4p3/1bB1n3/5N2/PPPP1PPP/RNBQ1RK1 w kq - 2 6", "K1K4Q/8/R3K3/4K3/P3K2R/P7/PP6/8 w kq - 2 6", "r3kp1r/1Q6/8/3Q4/7Q/3Q4/1QQ5/R2PK2R w KQkq - 2 6"
    //"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", "rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3"
    Board b("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq 2 6", 2);
    Engine eng( b.get_BK(), b.get_BQ(), b.get_BR(), b.get_BB(), b.get_BN(), b.get_BP(), b.get_WK(), b.get_WQ(), b.get_WR(), b.get_WB(), b.get_WN(), b.get_WP(), b.get_c() );
    b.print_board();
    //cout << b.choose_sq();
    //cout << "\n\n";

    //eng.print_bitb(11);
    //cout << "\n";
    //print_board(eng.pawn_moves(0));
    //cout << "\n";
    //cout << get_lsb_ind(0x0001000000000000);
    //cout << "\n";

    cout << eng.eval_board() << endl;
    eng.set_piles(4);
    auto start = chrono::high_resolution_clock::now();
    cout << eng.calc_move(-10000000, 10000000, 4) << endl;
    auto end = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::microseconds>(end - start);

    cout << duration.count() << " micro-sec\n";
    cout << eng.eval_board() << endl;

    //eng.print_bitb(8);
    //cout << "\n";
    //print_board(eng.queen_attacks(0));
    //print_the(eng.slider_atk(7, 0));
    return 0;
}