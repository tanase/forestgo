#include "feature_extractor.h"
#include "transform/transformer.h"

namespace forest_go {

std::pair<std::vector<int>, int> FeatureExtractor::extract_features(const Board& board) {
    const int board_size = board.get_size();
    const int grid_size = board_size * board_size;
    
    const auto& history = board.get_move_history();
    int transform_id = 0;

    // Find the transform based on the last move, if history is not empty.
    if (!history.empty()) {
        const Move& last_move = history.back();
        if (!last_move.is_pass()) {
            transform_id = Transformer::find_canonical_transform(last_move.x, last_move.y, board_size);
        }
    }

    // --- Apply transform to create normalized features ---
    std::vector<int> features;
    features.resize(grid_size + 3);

    // 1. Add transformed board points to the feature vector
    for (int y = 0; y < board_size; ++y) {
        for (int x = 0; x < board_size; ++x) {
            auto transformed_coords = Transformer::apply_transform(x, y, board_size, transform_id);
            int tx = transformed_coords.first;
            int ty = transformed_coords.second;
            features[ty * board_size + tx] = static_cast<int>(board.get_state(x, y));
        }
    }

    // 2. Add transformed last 3 moves to the feature vector
    int history_count = 0;
    for (auto it = history.rbegin(); it != history.rend() && history_count < 3; ++it) {
        const Move& move = *it;
        int feature_idx = grid_size + history_count;
        if (move.is_pass()) {
            features[feature_idx] = -1; // Use -1 for a pass
        } else {
            auto transformed_coords = Transformer::apply_transform(move.x, move.y, board_size, transform_id);
            features[feature_idx] = transformed_coords.second * board_size + transformed_coords.first;
        }
        history_count++;
    }

    // Pad with -1 if there are fewer than 3 moves in history
    while (history_count < 3) {
        features[grid_size + history_count] = -1;
        history_count++;
    }

    return {features, transform_id};
}

} // namespace forest_go