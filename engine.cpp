#include "magicbitb.cpp"
using namespace std;

class Engine
{
    private:
        int ahead;
        int curr_player = white;
        int en_pass_sq = -1;
        int c_rights = 0;
        //black bitboards
        uint64_t black_pawn = 0x0000000000000000;
        uint64_t black_knight = 0x0000000000000000;
        uint64_t black_bishop = 0x0000000000000000;
        uint64_t black_rook = 0x0000000000000000;
        uint64_t black_queen = 0x0000000000000000;
        uint64_t black_king = 0x0000000000000000;
        //white bitboards
        uint64_t white_pawn = 0x0000000000000000;
        uint64_t white_knight = 0x0000000000000000;
        uint64_t white_bishop = 0x0000000000000000;
        uint64_t white_rook = 0x0000000000000000;
        uint64_t white_queen = 0x0000000000000000;
        uint64_t white_king = 0x0000000000000000;
        //not rank, the first bit next to the semi colon is the LSB
        uint64_t not_A_file = 0b1111111011111110111111101111111011111110111111101111111011111110;
        uint64_t not_B_file = 0b1111110111111101111111011111110111111101111111011111110111111101;
        uint64_t not_G_file = 0b1011111110111111101111111011111110111111101111111011111110111111;
        uint64_t not_H_file = 0b0111111101111111011111110111111101111111011111110111111101111111;
        uint64_t seventh_rank = 0x000000000000FF00;
        uint64_t second_rank = 0x00FF000000000000;
        uint64_t c_blk_b_R = 0x0000000000000060;  //0110 1110 = possible castling blocker
        uint64_t c_blk_b_L = 0x000000000000000E;
        uint64_t c_blk_w_L = 0x0E00000000000000;
        uint64_t c_blk_w_R = 0x6000000000000000;

    public:
        Engine ()
        {
            ahead = 10;
        }

        Engine (uint64_t BK, uint64_t BQ, uint64_t BR, uint64_t BB, uint64_t BN, uint64_t BP, uint64_t WK, uint64_t WQ, uint64_t WR, uint64_t WB, uint64_t WN, uint64_t WP, int right){
            black_king = BK;
            black_queen = BQ;
            black_rook = BR;
            black_bishop = BB;
            black_knight = BN;
            black_pawn = BP;
            white_king = WK;
            white_queen = WQ;
            white_rook = WR;
            white_bishop = WB;
            white_knight = WN;
            white_pawn = WP;
            ahead = 10;
            c_rights = right;
        }

        void set_piles(int piles){
            ahead = piles;
        }

        //sets the boards for the begining
        void set_boards(uint64_t BK, uint64_t BQ, uint64_t BR, uint64_t BB, uint64_t BN, uint64_t BP, uint64_t WK, uint64_t WQ, uint64_t WR, uint64_t WB, uint64_t WN, uint64_t WP){
            black_king = BK;
            black_queen = BQ;
            black_rook = BR;
            black_bishop = BB;
            black_knight = BN;
            black_pawn = BP;
            white_king = WK;
            white_queen = WQ;
            white_rook = WR;
            white_bishop = WB;
            white_knight = WN;
            white_pawn = WP;
        }

        uint64_t pick_board(int b_num){
            switch (b_num)
            {
                case 0:
                    return black_king;
                case 1:
                    return black_queen;
                case 2:
                    return black_rook;
                case 3:
                    return black_bishop;
                case 4:
                    return black_knight;
                case 5:
                    return black_pawn;
                case 6:
                    return white_king;
                case 7:
                    return white_queen;
                case 8:
                    return white_rook;
                case 9:
                    return white_bishop;
                case 10:
                    return white_knight;
                case 11:
                    return white_pawn;
            }
        }

        void print_bitb(int num){
            print_board(pick_board(num));
        }

        uint64_t all_oppose(int play){
            if(play){
                return white_king | white_queen | white_rook | white_bishop | white_knight | white_pawn;
            }

            return black_king | black_queen | black_rook | black_bishop | black_knight | black_pawn;
        }

        //piece attacks
        uint64_t pawn_atk_map(int play, uint64_t pawns){
            uint64_t attacks = 0;

            if(play){
                attacks |= ((not_A_file & pawns) << 7);
                attacks |= ((not_H_file & pawns) << 9);
            }
            else{
                attacks |= ((not_A_file & pawns) >> 9);
                attacks |= ((not_H_file & pawns) >> 7);
            }

            return attacks & all_oppose(play);
        }

        uint64_t pawn_move_map(int play, uint64_t pawns){
            uint64_t moves = 0;
            uint64_t blockers = black_king | black_queen | black_rook | black_bishop | black_knight | black_pawn;
            blockers |= white_king | white_queen | white_rook | white_bishop | white_knight | white_pawn;
            blockers ^= pawns; //removes pawns

            //depending on the current colour playing does a south or north fill
            blockers &= play ? south_fill(pawns) : north_fill(pawns);//this line removes unnessesscary blockers
            blockers = play ? south_fill(blockers) : north_fill(blockers); //takes into account moves that go past them 

            if(play){
                moves |= (seventh_rank & pawns) << 16;
                moves |= pawns << 8;
            }
            else{
                moves |= (second_rank & pawns) >> 16;
                moves |= pawns >> 8;
            }

            //bitwise & moves and pawns to take account the pawns that block others movements and merges them with blockers
            blockers |= (moves & pawns);
            blockers &= (moves); //finds the moves which are not possible
            return (blockers ^ moves); // uses xor so that the not possible moves are removed from the bitboard of all moves
        }

        uint64_t pawn_attacks(int play){
            uint64_t pawns = play ? black_pawn : white_pawn;

            return pawn_atk_map(play, pawns);
        }

        uint64_t pawn_attacks(int play, int square){
            uint64_t pawns = 1ULL << square;

            return pawn_atk_map(play, pawns);
        }

        //moves pawns by making a blocker map and taking out the pawn map
        uint64_t pawn_moves(int play){
            uint64_t pawns = play ? black_pawn : white_pawn;

            return pawn_move_map(play, pawns);
        }

        uint64_t pawn_moves(int play, int square){
            uint64_t pawns = 1ULL << square;

            return pawn_move_map(play, pawns);
        }

        uint64_t kn_atk_map(int play, uint64_t knights){
            uint64_t attacks = 0;

            attacks |= (not_H_file & not_G_file & knights) << 10;
            attacks |= (not_H_file & knights) << 17;
            attacks |= (not_H_file & not_G_file & knights) >> 6;
            attacks |= (not_H_file & knights) >> 15;

            attacks |= (not_A_file & not_B_file & knights) >> 10;
            attacks |= (not_A_file & knights) >> 17;
            attacks |= (not_A_file & not_B_file & knights) << 6;
            attacks |= (not_A_file & knights) << 15;

            return attacks;
        }

        uint64_t knight_attacks(int play){
            uint64_t knights = play ? black_knight : white_knight;

            return kn_atk_map(play, knights);
        }

        uint64_t knight_attacks(int play, int square){
            uint64_t knights = 1ULL << square;

            return kn_atk_map(play, knights);
        }

        //king attacks doesnt get a seperate attack map function as there is only 1 king when playing proper chess 
        uint64_t king_attacks(int play){
            uint64_t attacks = 0;
            uint64_t king = play ? black_king : white_king;

            attacks |= ((not_A_file & king) >> 9);
            attacks |= ((not_A_file & king) >> 1);
            attacks |= ((not_A_file & king) << 7);

            attacks |= ((not_H_file & king) << 9);
            attacks |= ((not_H_file & king) << 1);
            attacks |= ((not_H_file & king) >> 7);

            attacks |= (king << 8);
            attacks |= (king >> 8);

            return attacks;
        }

        uint64_t slider_atk(int sq, int bishop){
            uint64_t all_b = black_king + black_queen + black_rook + black_bishop + black_knight + black_pawn;
            all_b += white_king + white_queen + white_rook + white_bishop + white_knight + white_pawn;

            uint64_t blockers = all_b & (bishop ? bishop_blk_m[sq] : rook_blk_m[sq]);

            int index = bishop ? transform(blockers, b_magics[sq], BBits[sq]) : transform(blockers, r_magics[sq], RBits[sq]);
            
            return (bishop ? b_atk_tables[sq][index] : r_atk_tables[sq][index]);
        }

        uint64_t get_all_atks(uint64_t board, int bishop){
            uint64_t atks = 0ULL;

            while(board){
                int ind = get_lsb_ind(board);
                board &= (board - 1);
                atks |= slider_atk(ind, bishop);
            }

            return atks;
        }

        uint64_t rook_attacks(int play){
            uint64_t curr_board = play ? black_rook : white_rook;
            return get_all_atks(curr_board, 0);
        }

        uint64_t bishop_attacks(int play){
            uint64_t curr_board = play ? black_bishop : white_bishop;
            return get_all_atks(curr_board, 1);
        }

        uint64_t queen_attacks(int play){
            uint64_t curr_board = play ? black_queen : white_queen;
            uint64_t atks = get_all_atks(curr_board, 0);
            atks |= get_all_atks(curr_board, 1);
            return atks;
        }
        
        uint64_t castle_move(int play){
            int side_r = play ? (c_rights & 12) : (c_rights & 3);
            uint64_t board = play ? black_king : white_king;
            uint64_t rooks = play ? black_rook : white_rook;
            uint64_t castle = 0ULL;

            uint64_t all_b = black_king + black_queen + black_rook + black_bishop + black_knight + black_pawn;
            all_b += white_king + white_queen + white_rook + white_bishop + white_knight + white_pawn;

            uint64_t blk_R = all_b & (play ? c_blk_b_R : c_blk_w_R);
            uint64_t blk_L = all_b & (play ? c_blk_b_L : c_blk_w_L);

            if( !(blk_R) && ( side_r & (play ? 4 : 2) ) && (rooks & board << 3)){ castle |= (board << 2); }

            if( !(blk_L) && ( side_r & (play ? 8 : 1) ) && (rooks & board >> 4)){ castle |= (board >> 2); }

            return castle;
        }

        //evalutaes a given bitbard, iyts not dones yet as we need to make the eval boards
        int eval_board(int board_num){
            uint64_t b_val = pick_board(board_num);
            //int* eval_b = 
            
            switch (board_num)
            {
                case 0:
                    print_board(black_king);
                    break;
                case 1:
                    print_board(black_queen);
                    break;
                case 2:
                    print_board(black_rook);
                    break;
                case 3:
                    print_board(black_bishop);
                    break;
                case 4:
                    print_board(black_knight);
                    break;
                case 5:
                    print_board(black_pawn);
                    break;
                case 6:
                    print_board(white_king);
                    break;
                case 7:
                    print_board(white_queen);
                    break;
                case 8:
                    print_board(white_rook);
                    break;
                case 9:
                    print_board(white_bishop);
                    break;
                case 10:
                    print_board(white_knight);
                    break;
                case 11:
                    print_board(white_pawn);
                    break;
                default:
                    break;
            }
        }
        //need to be able to evaluate how favourable a current position is
        int eval_pos(){

            for(int i = 0; i < 12; i++){
                switch(i){
                    case 0:
                        print_board(black_king);
                        break;
                    case 1:
                        print_board(black_queen);
                        break;
                    case 2:
                        print_board(black_rook);
                        break;
                    case 3:
                        print_board(black_bishop);
                        break;
                    case 4:
                        print_board(black_knight);
                        break;
                    case 5:
                        print_board(black_pawn);
                        break;
                    case 6:
                        print_board(white_king);
                        break;
                    case 7:
                        print_board(white_queen);
                        break;
                    case 8:
                        print_board(white_rook);
                        break;
                    case 9:
                        print_board(white_bishop);
                        break;
                    case 10:
                        print_board(white_knight);
                        break;
                    case 11:
                        print_board(white_pawn);
                        break;
                    default:
                        break;
                }
            }
            
        }
        
        int addr_to_num(uint64_t* addr){
            if(addr == &white_pawn){ return 1; }
            else if(addr == &white_knight){ return 2; }
            else if(addr == &white_bishop){ return 3; }
            else if(addr == &white_rook){ return 4; }
            else if(addr == &white_queen){ return 5; }
            else if(addr == &white_king){ return 6; }
            else if(addr == &black_pawn){ return 7; }
            else if(addr == &black_knight){ return 8; }
            else if(addr == &black_bishop){ return 9; }
            else if(addr == &black_rook){ return 10; }
            else if(addr == &black_queen){ return 11; }
            else if(addr == &black_king){ return 12; }
        }

        uint64_t* to_addr(int num){
            if(num == 1){ return &white_pawn; }
            else if(num == 2){ return &white_knight; }
            else if(num == 3){ return &white_bishop; }
            else if(num == 4){ return &white_rook; }
            else if(num == 5){ return &white_queen; }
            else if(num == 6){ return &white_king; }
            else if(num == 7){ return &black_pawn; }
            else if(num == 8){ return &black_knight; }
            else if(num == 9){ return &black_bishop; }
            else if(num == 10){ return &black_rook; }
            else if(num == 11){ return &black_queen; }
            else if(num == 12){ return &black_king; }
        }

        uint64_t which_attk(int num, int play, int sq){
            if(num == 1 || num == 7){ return pawn_attacks(play, sq); }
            else if(num == 2 || num == 8){ return knight_attacks(play, sq); }
            else if(num == 3 || num == 9){ return slider_atk(sq, 1); }
            else if(num == 4  || num == 10){ return slider_atk(sq, 0); }
            else if(num == 5 || num == 11){ return ( slider_atk(sq, 1) | slider_atk(sq, 0) ); }
            else if(num == 6 || num == 12){ return king_attacks(play); }
        }

        uint32_t* generate_moves_basic(int play, uint32_t moves[512]){
            for(int i = 0; i < 512; i++){moves[i] = 0;}

            int i = 0;
            int cur_b = play ? 7 : 1;
            int end = cur_b + 6;

            while( (i < 512) && (cur_b < end)){
                uint64_t board_val = *(to_addr(cur_b));
                int count = 0;

                while(board_val){
                    int sq = get_lsb_ind(board_val);
                    board_val &= (board_val - 1);
                    uint64_t attk_b = which_attk(cur_b, play, sq);

                    while(attk_b){
                        int targ = get_lsb_ind(attk_b);
                        attk_b &= (attk_b - 1);
                        uint64_t* targ_b = figure_board(targ);

                        moves[i] = (targ_b == nullptr) ? ((cur_b) | (sq << 8) | (targ << 14)) : ((cur_b) | (addr_to_num(targ_b) << 4) | (sq << 8) | (targ << 14));
                        i++;
                        //count++;
                        
                        if(i == 512){ break; }
                    }
                }
                cur_b++;
            }
            return moves;
        }

        //a move can be encoded in binary we just need to figure out the amount of bits
        int calc_move( int depth ){
            if(depth == 0){
                return 1;
            }

            int bestM = 0;
            int bestS = 0;

            uint32_t moves[512];
            uint32_t* moveP = generate_moves_basic(curr_player, moves);
            int ind = 0;

            uint64_t save_wp = white_pawn, save_wkn = white_knight, save_wb = white_bishop, save_wr = white_rook, save_wq = white_queen, save_wk = white_king;
            uint64_t save_bp = black_pawn, save_bkn = black_knight, save_bb = black_bishop, save_br = black_rook, save_bq = black_queen, save_bk = black_king;
            int saveP = curr_player;
            int saveRi = c_rights;
            int saveEn = en_pass_sq;

            while(ind < 512 && moveP[ind] != 0){
                uint32_t currM = moveP[ind];
                int sourceB = (currM & 15), targB = ( (currM >> 4) & 15 ), sq = ( (currM >> 8) & 63 ), targ = ( (currM >> 14) & 63 );
                
                uint64_t* from = to_addr(sourceB); uint64_t* to = to_addr(targB);
                make_move(sq, targ, from, to, -1, 0);
                curr_player = !curr_player;
                uint64_t atkM = which_attk(sourceB, curr_player, sq);

                if(is_legal(targ, from, to, atkM)){
                    int cur_score = calc_move(depth - 1);

                    if( bestM == 0 || (cur_score <= bestS && !curr_player) || (curr_player && cur_score >= bestS) ){
                        bestS = cur_score;
                        bestM = currM;
                    }
                }

                white_pawn = save_wp, white_knight = save_wkn, white_bishop = save_wb, white_rook = save_wr, white_queen = save_wq, white_king = save_wk;
                black_pawn = save_bp, black_knight = save_bkn, black_bishop = save_bb, black_rook = save_br, black_queen = save_bq, black_king = save_bk;
                curr_player = saveP;
                en_pass_sq = saveEn;
                c_rights = saveRi;

                ind++;
            }

            if(depth == ahead){ return bestM; }
            return bestS;
        }

        //this is to figure out the address of thetarget board and the piece to be moved board
        uint64_t* figure_board(uint64_t from){
            uint64_t target_sq = 1ULL << from;

            if(target_sq & white_pawn > 0){ return &white_pawn; }

            else if(target_sq & white_pawn > 0){ return &white_pawn; }

            else if(target_sq & white_knight > 0){ return &white_knight; }

            else if(target_sq & white_bishop > 0){ return &white_bishop; }

            else if(target_sq & white_rook > 0){ return &white_rook; }

            else if(target_sq & white_queen > 0){ return &white_queen; }

            else if(target_sq & white_king > 0){ return &white_king; }

            else if(target_sq & black_pawn > 0){ return &black_pawn; }

            else if(target_sq & black_knight > 0){ return &black_knight; }

            else if(target_sq & black_bishop > 0){ return &black_bishop; }

            else if(target_sq & black_rook > 0){ return &black_rook; }

            else if(target_sq & black_queen > 0){ return &black_queen; }

            else if(target_sq & black_king > 0){ return &black_king; }

            else{
                return nullptr;
            }
        }

        bool same_team(uint64_t* taken_board){
            uint64_t* pawn_board = curr_player ? &white_pawn : &black_pawn;
            uint64_t* knight_board = curr_player ? &white_knight : &black_knight;
            uint64_t* bishop_board = curr_player ? &white_bishop : &black_bishop;
            uint64_t* rook_board = curr_player ? &white_rook : &black_rook;
            uint64_t* queen_board = curr_player ? &white_queen : &black_queen;
            uint64_t* king_board = curr_player ? &white_king : &black_king;

            if(taken_board == pawn_board || taken_board == knight_board || taken_board == bishop_board ||
            taken_board == rook_board || taken_board == queen_board || taken_board == king_board){
                return true;
            }
            else{ return false; }
        }

        uint64_t right_move(uint64_t* board, int play){
            uint64_t comp = *board;

            if(comp == play ? black_king : white_king){ return king_attacks(play); }
            else if(comp == play ? black_queen : white_queen){ return queen_attacks(play); }
            else if(comp == play ? black_rook : white_rook){ return rook_attacks(play); }
            else if(comp == play ? black_bishop : white_bishop){ return bishop_attacks(play); }
            else if(comp == play ? black_knight : white_knight){ return knight_attacks(play); }
            else{ return pawn_moves(play); }
        }

        bool is_legal(int target, uint64_t* piece_board, uint64_t* taken_board, uint64_t atk_map){
            if(piece_board == nullptr){ return false; }

            if(taken_board != nullptr){
                if(piece_board == taken_board){ return false; }

                else if( same_team(taken_board) ){ return false; }
            }

            if( ( atk_map & (1ULL << target) ) == 0 ){ return false; }

            if( king_check(curr_player) ){ return false; }

            return true;
        }

        uint64_t* promotion_board(int promote){
            switch(promote){
                    case(0):
                        return curr_player ? &black_knight : &white_knight;
                    case(1):
                        return curr_player ? &black_bishop : &white_bishop;
                    case(2):
                        return curr_player ? &black_rook : &white_rook;
                    case(3):
                        return curr_player ? &black_queen : &white_queen;
                    default:
                        return nullptr;
                }
        }
        
        //need functions to make and undo moves, paramaeters subject to change
        void make_move(int pos, int target, uint64_t* from, uint64_t* to, int spc_move, int promote){
            //spc_move = special move aka promotion, enpassent and castling, promote tells what piece it is
            *from -= (1ULL << pos);
            *from += (1ULL << target);

            if(to != nullptr){
                if(spc_move == 1){ //enpassent
                    *to -= 1ULL << ( curr_player ? (target - 8) : (target + 8) );
                }
                else{ *to -= ( (uint64_t) 1 << target ); }
            }

            if(spc_move == 0){//promotion
                *promotion_board(promote) |= 1ULL << target;
                *from -= 1ULL << target;
            }

            else if(spc_move == 2){//castling

            }
        }

        //reverses the operation done to make the move to revert the board back to its original state
        //may not be needed for the engine side
        void undo_move(int pos, int target, uint64_t* piece_b, uint64_t* taken_p, int spc_move, int promote){
            *piece_b -= ((uint64_t) 1 << target);
            *piece_b += ((uint64_t) 1 << pos);

            if(taken_p != nullptr){
                if(*piece_b == (curr_player ? black_pawn : white_pawn) && target == en_pass_sq){
                    *taken_p += 1ULL << ( curr_player ? (target - 8) : (target + 8) );
                }
                else{ *taken_p += ( (uint64_t) 1 << target ); }
            }

            if(promote > -1){
                *promotion_board(promote) ^= 1ULL << target;
                *piece_b += 1ULL << target;
            }
        }

        bool king_check(int play){ return is_atkd( get_lsb_ind(play ? black_king : white_king), play); }

        bool is_atkd(int square, int play){
            uint64_t enemy_atks = king_attacks(!play) | queen_attacks(!play) | rook_attacks(!play)
                                  | bishop_attacks(!play) | knight_attacks(!play) | pawn_attacks(!play);
            return (1ULL << square) & enemy_atks;
        }

        bool is_stale(){
            bool check = king_check(curr_player);
            uint64_t attacks = king_attacks(curr_player) | queen_attacks(curr_player) | rook_attacks(curr_player)
                                  | bishop_attacks(curr_player) | knight_attacks(curr_player) | pawn_attacks(curr_player);
            
            return (attacks == 0) && !check;
        }

        bool is_mate(){}

        bool end_game(){}
};