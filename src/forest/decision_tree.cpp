#include "decision_tree.h"
#include <algorithm>
#include <numeric>
#include <random>
#include <set>
#include <fstream>
#include <sstream>
#include <string>

namespace forest_go {

// ... (previous code remains the same) ...

void DecisionTree::save(std::ostream& os) const {
    os << max_depth << " " << min_samples_leaf << " " << features_per_node << "\n";
    save_node(os, root.get());
}

void DecisionTree::load(std::istream& is) {
    is >> max_depth >> min_samples_leaf >> features_per_node;
    std::string line;
    std::getline(is, line); // Consume the rest of the line
    root = load_node(is);
}

void DecisionTree::save_node(std::ostream& os, const Node* node) const {
    if (!node) return;
    os << node->is_leaf << " ";
    if (node->is_leaf) {
        os << node->predictions.size() << " ";
        for (const auto& pair : node->predictions) {
            os << pair.first << " " << pair.second << " ";
        }
        os << "\n";
    } else {
        os << node->feature_index << " " << node->threshold << "\n";
        save_node(os, node->left.get());
        save_node(os, node->right.get());
    }
}

std::unique_ptr<Node> DecisionTree::load_node(std::istream& is) {
    bool is_leaf;
    is >> is_leaf;
    if (is.fail()) return nullptr;

    auto node = std::make_unique<Node>();
    node->is_leaf = is_leaf;

    if (is_leaf) {
        size_t map_size;
        is >> map_size;
        for (size_t i = 0; i < map_size; ++i) {
            int key;
            double value;
            is >> key >> value;
            node->predictions[key] = value;
        }
    } else {
        is >> node->feature_index >> node->threshold;
        node->left = load_node(is);
        node->right = load_node(is);
    }
    return node;
}

// ... (rest of the file remains the same) ...

DecisionTree::DecisionTree(int max_depth, int min_samples_leaf, int features_per_node)
    : max_depth(max_depth), min_samples_leaf(min_samples_leaf), features_per_node(features_per_node) {}

void DecisionTree::train(const std::vector<std::vector<int>>& features, const std::vector<int>& labels) {
    if (features.empty()) return;
    // If features_per_node is not set, use sqrt of total features
    if (this->features_per_node == 0) {
        //this->features_per_node = static_cast<int>(sqrt(features[0].size()));
        // 囲碁でsqrtは少なすぎる気がするので、features[0].size() / 2に変更
        this->features_per_node = static_cast<int>(features[0].size() / 2);
    }
    root = build_tree(features, labels, 0);
}

std::map<int, double> DecisionTree::predict(const std::vector<int>& feature_vector) const {
    Node* node = root.get();
    while (node && !node->is_leaf) {
        if (feature_vector[node->feature_index] <= node->threshold) {
            node = node->left.get();
        } else {
            node = node->right.get();
        }
    }
    return node ? node->predictions : std::map<int, double>();
}

std::unique_ptr<Node> DecisionTree::build_tree(const std::vector<std::vector<int>>& features, const std::vector<int>& labels, int depth) {
    // Base cases for stopping recursion
    if (depth >= max_depth || labels.size() < min_samples_leaf || std::set<int>(labels.begin(), labels.end()).size() == 1) {
        return create_leaf(labels);
    }

    auto best_split = find_best_split(features, labels);
    int best_feature_idx = best_split.first;
    int best_threshold = best_split.second;

    // If no valuable split was found
    if (best_feature_idx == -1) {
        return create_leaf(labels);
    }

    // Split the dataset based on the best split found
    std::vector<std::vector<int>> left_features, right_features;
    std::vector<int> left_labels, right_labels;
    for (size_t i = 0; i < features.size(); ++i) {
        if (features[i][best_feature_idx] <= best_threshold) {
            left_features.push_back(features[i]);
            left_labels.push_back(labels[i]);
        } else {
            right_features.push_back(features[i]);
            right_labels.push_back(labels[i]);
        }
    }

    // Create a decision node
    auto node = std::make_unique<Node>();
    node->feature_index = best_feature_idx;
    node->threshold = best_threshold;
    node->left = build_tree(left_features, left_labels, depth + 1);
    node->right = build_tree(right_features, right_labels, depth + 1);
    return node;
}

std::pair<int, int> DecisionTree::find_best_split(const std::vector<std::vector<int>>& features, const std::vector<int>& labels) {
    int best_feature = -1;
    int best_threshold = -1;
    double best_gini_gain = -1.0;

    double current_gini = calculate_gini(labels);
    int num_features = features[0].size();

    // Generate a random subset of feature indices
    std::vector<int> feature_indices(num_features);
    std::iota(feature_indices.begin(), feature_indices.end(), 0);
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(feature_indices.begin(), feature_indices.end(), g);

    int features_to_check = std::min(this->features_per_node, num_features);

    for (int i = 0; i < features_to_check; ++i) {
        int feature_idx = feature_indices[i];
        
        // Find unique values for the current feature to use as potential thresholds
        std::set<int> unique_values;
        for(const auto& f : features) {
            unique_values.insert(f[feature_idx]);
        }

        for (int threshold : unique_values) {
            std::vector<int> left_labels, right_labels;
            for (size_t j = 0; j < features.size(); ++j) {
                if (features[j][feature_idx] <= threshold) {
                    left_labels.push_back(labels[j]);
                } else {
                    right_labels.push_back(labels[j]);
                }
            }

            if (left_labels.empty() || right_labels.empty()) continue;

            double gini_left = calculate_gini(left_labels);
            double gini_right = calculate_gini(right_labels);
            double weighted_gini = (left_labels.size() * gini_left + right_labels.size() * gini_right) / labels.size();
            double gini_gain = current_gini - weighted_gini;

            if (gini_gain > best_gini_gain) {
                best_gini_gain = gini_gain;
                best_feature = feature_idx;
                best_threshold = threshold;
            }
        }
    }

    return {best_feature, best_threshold};
}

double DecisionTree::calculate_gini(const std::vector<int>& labels) {
    if (labels.empty()) return 0.0;
    std::map<int, int> counts;
    for (int label : labels) {
        counts[label]++;
    }
    double impurity = 1.0;
    for (auto const& [label, count] : counts) {
        double prob = static_cast<double>(count) / labels.size();
        impurity -= prob * prob;
    }
    return impurity;
}

std::unique_ptr<Node> DecisionTree::create_leaf(const std::vector<int>& labels) {
    auto node = std::make_unique<Node>();
    node->is_leaf = true;
    std::map<int, int> counts;
    for (int label : labels) {
        counts[label]++;
    }
    for (auto const& [label, count] : counts) {
        node->predictions[label] = static_cast<double>(count) / labels.size();
    }
    return node;
}

} // namespace forest_go