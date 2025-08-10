#include "board.h"
#include <iostream>
#include <stdexcept>
#include <set>

namespace forest_go {

Board::Board(int size) : board_size(size), grid(size * size, PointState::EMPTY) {
    if (size <= 0) {
        throw std::invalid_argument("Board size must be positive.");
    }
}

int Board::place_stone(const Move& move) {
    if (move.is_pass()) {
        return 0;
    }
    if (move.x < 0 || move.x >= board_size || move.y < 0 || move.y >= board_size) {
        throw std::out_of_range("Move is outside the board.");
    }
    if (get_state(move.x, move.y) != PointState::EMPTY) {
        throw std::runtime_error("Point is already occupied.");
    }

    PointState current_player_state = player_to_state(move.player);
    grid[move.y * board_size + move.x] = current_player_state;

    int captured_stones = 0;
    int dx[] = {0, 0, 1, -1};
    int dy[] = {1, -1, 0, 0};

    // Check neighbors for captures
    for (int i = 0; i < 4; ++i) {
        int nx = move.x + dx[i];
        int ny = move.y + dy[i];

        if (nx < 0 || nx >= board_size || ny < 0 || ny >= board_size) continue;
        
        PointState neighbor_state = get_state(nx, ny);
        if (neighbor_state != PointState::EMPTY && neighbor_state != current_player_state) {
            std::vector<bool> visited(board_size * board_size, false);
            GroupAnalysis group = analyze_group(nx, ny, visited);
            if (group.liberties == 0) {
                captured_stones += group.stones.size();
                remove_stone_group(group.stones);
            }
        }
    }

    // Suicide move check
    std::vector<bool> visited(board_size * board_size, false);
    GroupAnalysis own_group = analyze_group(move.x, move.y, visited);
    if (own_group.liberties == 0) {
        // This is a suicide move, which is illegal unless it captures stones.
        if (captured_stones == 0) {
            grid[move.y * board_size + move.x] = PointState::EMPTY; // Revert the move
            throw std::runtime_error("Illegal suicide move.");
        }
    }

    if (move.player == Player::BLACK) {
        white_captures += captured_stones;
    } else {
        black_captures += captured_stones;
    }

    move_history.push_back(move);
    return captured_stones;
}

const std::vector<Move>& Board::get_move_history() const {
    return move_history;
}

GroupAnalysis Board::analyze_group(int x, int y, std::vector<bool>& visited) {
    std::vector<std::pair<int, int>> group_stones;
    std::set<std::pair<int, int>> group_liberties;
    std::vector<std::pair<int, int>> stack;
    
    PointState target_color = get_state(x, y);
    if (target_color == PointState::EMPTY) {
        return {};
    }

    stack.push_back({x, y});
    visited[y * board_size + x] = true;

    int dx[] = {0, 0, 1, -1};
    int dy[] = {1, -1, 0, 0};

    while (!stack.empty()) {
        std::pair<int, int> current = stack.back();
        stack.pop_back();
        group_stones.push_back(current);

        for (int i = 0; i < 4; ++i) {
            int nx = current.first + dx[i];
            int ny = current.second + dy[i];

            if (nx < 0 || nx >= board_size || ny < 0 || ny >= board_size) continue;

            if (visited[ny * board_size + nx]) continue;

            PointState neighbor_state = get_state(nx, ny);
            if (neighbor_state == PointState::EMPTY) {
                group_liberties.insert({nx, ny});
            } else if (neighbor_state == target_color) {
                visited[ny * board_size + nx] = true;
                stack.push_back({nx, ny});
            }
        }
    }

    return { (int)group_liberties.size(), group_stones };
}

void Board::remove_stone_group(const std::vector<std::pair<int, int>>& stones) {
    for (const auto& stone : stones) {
        grid[stone.second * board_size + stone.first] = PointState::EMPTY;
    }
}

PointState Board::player_to_state(Player player) const {
    return (player == Player::BLACK) ? PointState::BLACK : PointState::WHITE;
}

PointState Board::get_state(int x, int y) const {
    if (x < 0 || x >= board_size || y < 0 || y >= board_size) {
        throw std::out_of_range("Coordinates are out of board bounds.");
    }
    return grid[y * board_size + x];
}

int Board::get_size() const { return board_size; }
int Board::get_black_captures() const { return black_captures; }
int Board::get_white_captures() const { return white_captures; }

void Board::display() const {
    // Column headers (1, 2, 3, ...)
    std::cout << "   ";
    for (int i = 0; i < board_size; ++i) {
        printf("%2d", i + 1);
    }
    std::cout << std::endl;

    for (int y = 0; y < board_size; ++y) {
        // Row headers (1, 2, 3, ...)
        printf("%2d ", y + 1);
        for (int x = 0; x < board_size; ++x) {
            std::cout << " " << state_to_char(get_state(x, y));
        }
        printf(" %2d\n", y + 1);
    }

    // Column headers at the bottom
    std::cout << "   ";
    for (int i = 0; i < board_size; ++i) {
        printf("%2d", i + 1);
    }
    std::cout << "\nCaptures B: " << black_captures << " W: " << white_captures << std::endl;
}

char Board::state_to_char(PointState state) const {
    switch (state) {
        case PointState::BLACK: return 'X';
        case PointState::WHITE: return 'O';
        default:                return '.';
    }
}

} // namespace forest_go