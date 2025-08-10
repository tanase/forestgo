#ifndef TRANSFORMER_H
#define TRANSFORMER_H

#include <utility>

namespace forest_go {

class Transformer {
public:
    // Finds which of the 8 symmetries moves the given (x, y) to a canonical position
    // (e.g., the upper-left triangular half of the board) and returns that transform's ID.
    static int find_canonical_transform(int x, int y, int board_size);

    // Applies one of the 8 symmetry transforms to the given coordinate.
    static std::pair<int, int> apply_transform(int x, int y, int board_size, int transform_id);

    // Applies the inverse of a transform to return a coordinate to its original position.
    static std::pair<int, int> apply_inverse_transform(int x, int y, int board_size, int transform_id);
};

} // namespace forest_go

#endif // TRANSFORMER_H
