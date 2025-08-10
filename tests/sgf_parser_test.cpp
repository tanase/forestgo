#include "../src/sgf/sgf_parser.h"
#include <cassert>
#include <iostream>
#include <cmath> // For fabs

using namespace forest_go;

void test_sgf_parser();

void test_sgf_parser() {
    std::cout << "  Running SGF Parser tests (with new requirements)..." << std::endl;

    // === Test Case: Mixed moves, passes, and special coordinates ===
    // B[pd] -> Normal move
    // W[]   -> Pass, should be recorded as {-1, -1}
    // B[tt] -> Normal move at coordinate 19,19
    std::string sgf_content = "(;FF[4]GM[1]SZ[19]KM[7.5];B[pd];W[];B[tt])";
    GameRecord record = SGFParser::parse_from_string(sgf_content);

    assert(record.board_size == 19);
    assert(record.moves.size() == 3);

    // --- Check move 1: B[pd] ---
    assert(record.moves[0].player == Player::BLACK);
    assert(record.moves[0].x == 15); // p
    assert(record.moves[0].y == 3);  // d
    assert(record.moves[0].is_pass() == false);

    // --- Check move 2: W[] ---
    assert(record.moves[1].player == Player::WHITE);
    assert(record.moves[1].is_pass() == true);

    // --- Check move 3: B[tt] ---
    assert(record.moves[2].player == Player::BLACK);
    assert(record.moves[2].x == 19); // t
    assert(record.moves[2].y == 19); // t
    assert(record.moves[2].is_pass() == false);

    std::cout << "  SGF Parser tests passed." << std::endl;
}