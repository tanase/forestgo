#include "transformer.h"
#include <vector>
#include <algorithm>

namespace forest_go {

// Helper function to apply a specific transform logic
std::pair<int, int> transform_logic(int x, int y, int board_size, int transform_id) {
    int n = board_size - 1;
    switch (transform_id) {
        case 0: return {x, y};       // Identity
        case 1: return {y, x};       // Transpose
        case 2: return {n - x, y};   // Flip horizontal
        case 3: return {x, n - y};   // Flip vertical
        case 4: return {n - y, x};   // Transpose + Flip horizontal
        case 5: return {y, n - x};   // Transpose + Flip vertical
        case 6: return {n - x, n - y}; // Rotate 180
        case 7: return {n - y, n - x}; // Transpose + Rotate 180
    }
    return {x, y}; // Should not happen
}

int Transformer::find_canonical_transform(int x, int y, int board_size) {
    int best_transform_id = 0;
    std::pair<int, int> best_coords = {x, y};

    for (int i = 1; i < 8; ++i) {
        auto current_coords = transform_logic(x, y, board_size, i);
        if (current_coords < best_coords) {
            best_coords = current_coords;
            best_transform_id = i;
        }
    }
    return best_transform_id;
}

std::pair<int, int> Transformer::apply_transform(int x, int y, int board_size, int transform_id) {
    return transform_logic(x, y, board_size, transform_id);
}

std::pair<int, int> Transformer::apply_inverse_transform(int x, int y, int board_size, int transform_id) {
    // Most of these transforms are their own inverse.
    // For example, flipping horizontally twice gets you back to the original.
    // The logic is symmetric.
    return transform_logic(x, y, board_size, transform_id);
}

} // namespace forest_go
