#ifndef RANDOM_FOREST_H
#define RANDOM_FOREST_H

#include "decision_tree.h"
#include <vector>
#include <memory>

namespace forest_go {

class RandomForest {
public:
    RandomForest(int num_trees = 100, int max_depth = 10, int min_samples_leaf = 1);

    // Train the forest.
    void train(const std::vector<std::vector<int>>& features, const std::vector<int>& labels);

    // Predict the outcome for a single data point by aggregating results from all trees.
    int predict(const std::vector<int>& feature_vector) const;

    // Save the forest to a specified directory.
    void save(const std::string& path) const;
    // Load the forest from a specified directory.
    void load(const std::string& path);

private:
    int num_trees;
    int max_depth;
    int min_samples_leaf;
    std::vector<DecisionTree> trees;
};

} // namespace forest_go

#endif // RANDOM_FOREST_H
