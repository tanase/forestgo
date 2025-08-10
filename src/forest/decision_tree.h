#ifndef DECISION_TREE_H
#define DECISION_TREE_H

#include <vector>
#include <memory>
#include <map>

namespace forest_go {

// Represents a single node in a decision tree.
struct Node {
    // For decision nodes
    int feature_index = -1; // Which feature to split on
    int threshold = 0;      // Value to split on (since our features are discrete)
    std::unique_ptr<Node> left = nullptr;
    std::unique_ptr<Node> right = nullptr;

    // For leaf nodes
    // Stores the probability distribution of outcomes (e.g., {BLACK: 0.8, WHITE: 0.2})
    std::map<int, double> predictions;
    bool is_leaf = false;
};

class DecisionTree {
public:
    DecisionTree(int max_depth = 10, int min_samples_leaf = 1, int features_per_node = 0);

    // Train the decision tree.
    // `labels` are the target values we want to predict (e.g., final owner of a point).
    void train(const std::vector<std::vector<int>>& features, const std::vector<int>& labels);

    // Predict the outcome for a single data point.
    std::map<int, double> predict(const std::vector<int>& feature_vector) const;

    void save(std::ostream& os) const;
    void load(std::istream& is);

private:
    std::unique_ptr<Node> root;
    int max_depth;
    int min_samples_leaf;
    int features_per_node; // Number of features to consider at each split

    // Recursive function to build the tree
    std::unique_ptr<Node> build_tree(const std::vector<std::vector<int>>& features, const std::vector<int>& labels, int depth);

    void save_node(std::ostream& os, const Node* node) const;
    std::unique_ptr<Node> load_node(std::istream& is);

    // Find the best feature and threshold to split the data
    // Returns {feature_index, threshold}
    std::pair<int, int> find_best_split(const std::vector<std::vector<int>>& features, const std::vector<int>& labels);

    // Calculate Gini impurity for a set of labels
    double calculate_gini(const std::vector<int>& labels);

    // Create a leaf node from a set of labels
    std::unique_ptr<Node> create_leaf(const std::vector<int>& labels);
};

} // namespace forest_go

#endif // DECISION_TREE_H
