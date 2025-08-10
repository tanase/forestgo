#ifndef SGF_PARSER_H
#define SGF_PARSER_H

#include <string>
#include <vector>
#include <optional>

namespace forest_go {

// Represents the player color
enum class Player {
    BLACK,
    WHITE
};

// Represents a single move on the board
struct Move {
    Player player;
    int x;
    int y;

    // Returns true if the move is a pass.
    bool is_pass() const {
        return x < 0 || y < 0;
    }
};

// Represents a full game record parsed from an SGF file
struct GameRecord {
    int board_size = 19;
    float komi = 7.5;
    std::string black_player_name;
    std::string white_player_name;
    std::string result;
    std::vector<Move> moves;
};

// Parses an SGF file into a GameRecord
class SGFParser {
public:
    // Parses the SGF file at the given path.
    // Throws std::runtime_error if the file cannot be opened.
    static GameRecord parse(const std::string& file_path);

    // Parses the SGF content from a string.
    static GameRecord parse_from_string(const std::string& content);

private:
    // Helper to convert SGF coordinate (e.g., "pd") to integer coordinates {x, y}
    // Returns {-1, -1} for pass or invalid coordinates.
    static std::pair<int, int> sgf_to_coords(const std::string& sgf_coords);
};

} // namespace forest_go

#endif // SGF_PARSER_H
