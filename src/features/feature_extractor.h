#ifndef FEATURE_EXTRACTOR_H
#define FEATURE_EXTRACTOR_H

#include <vector>
#include "../board/board.h"

namespace forest_go {

class FeatureExtractor {
public:
    // Converts the board state and recent move history into a feature vector.
    // Returns the feature vector and the transform_id that was used for normalization.
    static std::pair<std::vector<int>, int> extract_features(const Board& board);
};

} // namespace forest_go

#endif // FEATURE_EXTRACTOR_H
