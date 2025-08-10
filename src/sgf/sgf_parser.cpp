#include "sgf_parser.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>

namespace forest_go {

GameRecord SGFParser::parse(const std::string& file_path) {
    std::ifstream file(file_path);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + file_path);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return parse_from_string(buffer.str());
}

GameRecord SGFParser::parse_from_string(const std::string& content) {
    GameRecord record;
    size_t pos = 0;

    // This is a simplified parser. It doesn't handle game variations (trees).
    // It iterates through nodes (separated by ';') and extracts properties.
    while ((pos = content.find(';', pos)) != std::string::npos) {
        pos++; // Move past the ';'

        // Find the end of the current node's properties
        size_t node_end_pos = content.find(';', pos);
        if (node_end_pos == std::string::npos) {
            node_end_pos = content.find(')', pos); // Look for end of game tree
            if (node_end_pos == std::string::npos) {
                 node_end_pos = content.length();
            }
        }
        
        std::string node_content = content.substr(pos, node_end_pos - pos);

        // Helper lambda to extract a property value (e.g., "SZ[19]" -> "19")
        auto get_prop = [&](const std::string& prop_name) -> std::optional<std::string> {
            size_t prop_pos = node_content.find(prop_name);
            if (prop_pos != std::string::npos) {
                size_t val_start = node_content.find('[', prop_pos);
                size_t val_end = node_content.find(']', val_start);
                if (val_start != std::string::npos && val_end != std::string::npos) {
                    return node_content.substr(val_start + 1, val_end - val_start - 1);
                }
            }
            return std::nullopt;
        };

        // Extract metadata (usually in the first node)
        if (auto val = get_prop("SZ")) record.board_size = std::stoi(*val);
        if (auto val = get_prop("KM")) record.komi = std::stof(*val);
        if (auto val = get_prop("PB")) record.black_player_name = *val;
        if (auto val = get_prop("PW")) record.white_player_name = *val;
        if (auto val = get_prop("RE")) record.result = *val;

        // Extract moves
        if (auto val = get_prop("B")) {
            if (val->empty()) { // This is a pass, e.g., B[]
                record.moves.push_back({Player::BLACK, -1, -1});
            } else if (val->length() == 2) { // This is a regular move, e.g., B[pd] or B[tt]
                auto coords = sgf_to_coords(*val);
                record.moves.push_back({Player::BLACK, coords.first, coords.second});
            }
        } else if (auto val = get_prop("W")) {
            if (val->empty()) { // This is a pass, e.g., W[]
                record.moves.push_back({Player::WHITE, -1, -1});
            } else if (val->length() == 2) { // This is a regular move, e.g., W[pd] or W[tt]
                auto coords = sgf_to_coords(*val);
                record.moves.push_back({Player::WHITE, coords.first, coords.second});
            }
        }
        pos = node_end_pos;
    }

    return record;
}

std::pair<int, int> SGFParser::sgf_to_coords(const std::string& sgf_coords) {
    if (sgf_coords.length() != 2) {
        return {-1, -1}; // Pass or invalid format
    }
    // SGF uses 'a' for 0, 'b' for 1, etc.
    int x = sgf_coords[0] - 'a';
    int y = sgf_coords[1] - 'a';
    return {x, y};
}

} // namespace forest_go
