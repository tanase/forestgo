#ifndef BOARD_H
#define BOARD_H

#include <vector>
#include <string>
#include <utility> // For std::pair
#include "sgf/sgf_parser.h" // For Move and Player structs

namespace forest_go {

// Represents the state of a single intersection on the board
enum class PointState {
    EMPTY,
    BLACK,
    WHITE
};

// A helper struct to hold the result of a group analysis
struct GroupAnalysis {
    int liberties = 0;
    std::vector<std::pair<int, int>> stones;
};

class Board {
public:
    explicit Board(int size = 19);

    // Places a stone and handles any captures.
    // Returns the number of stones captured.
    int place_stone(const Move& move);

    PointState get_state(int x, int y) const;
    int get_size() const;
    int get_black_captures() const;
    int get_white_captures() const;
    const std::vector<Move>& get_move_history() const;

    void display() const;

private:
    const int board_size;
    std::vector<PointState> grid;
    std::vector<Move> move_history;
    int black_captures = 0;
    int white_captures = 0;

    // Analyzes a group of connected stones starting from (x, y).
    // It finds all stones in the group and counts their liberties.
    // `visited` is used to prevent recounting during the search.
    GroupAnalysis analyze_group(int x, int y, std::vector<bool>& visited);

    void remove_stone_group(const std::vector<std::pair<int, int>>& stones);

    PointState player_to_state(Player player) const;
    char state_to_char(PointState state) const;
};

} // namespace forest_go

#endif // BOARD_H