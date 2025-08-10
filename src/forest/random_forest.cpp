#include "random_forest.h"
#include <random>
#include <iostream>
#include <fstream>
#include <sys/stat.h>

namespace forest_go {

// ... (constructor and predict remain the same) ...

void RandomForest::save(const std::string& path) const {
    // First, clear the directory to remove any old model files.
    std::string command = "rm -rf " + path + " && mkdir -p " + path;
    int result = system(command.c_str());
    if (result != 0) {
        std::cerr << "Warning: Could not clear model directory." << std::endl;
    }

    for (size_t i = 0; i < trees.size(); ++i) {
        std::ofstream ofs(path + "/tree_" + std::to_string(i) + ".txt");
        trees[i].save(ofs);
    }
}

void RandomForest::load(const std::string& path) {
    trees.clear();
    int i = 0;
    while (true) {
        std::string tree_path = path + "/tree_" + std::to_string(i) + ".txt";
        std::ifstream ifs(tree_path);
        if (!ifs.good()) break;
        
        DecisionTree tree;
        tree.load(ifs);
        trees.push_back(std::move(tree));
        i++;
    }
    num_trees = trees.size();
    std::cout << "Loaded " << num_trees << " trees from " << path << std::endl;
}

// ... (rest of the file remains the same) ...
RandomForest::RandomForest(int num_trees, int max_depth, int min_samples_leaf)
    : num_trees(num_trees), max_depth(max_depth), min_samples_leaf(min_samples_leaf) {}

void RandomForest::train(const std::vector<std::vector<int>>& features, const std::vector<int>& labels) {
    if (features.empty()) return;

    trees.clear();
    trees.reserve(num_trees);

    // Setup for random sampling
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, features.size() - 1);

    for (int i = 0; i < num_trees; ++i) {
        std::cout << "Training tree " << i + 1 << "/" << num_trees << "..." << std::endl;

        // Create a bootstrap sample (sampling with replacement)
        std::vector<std::vector<int>> bootstrap_features;
        std::vector<int> bootstrap_labels;
        bootstrap_features.reserve(features.size());
        bootstrap_labels.reserve(labels.size());

        for (size_t j = 0; j < features.size(); ++j) {
            int rand_idx = distrib(gen);
            bootstrap_features.push_back(features[rand_idx]);
            bootstrap_labels.push_back(labels[rand_idx]);
        }

        // Train a new tree on the bootstrap sample
        DecisionTree tree(max_depth, min_samples_leaf);
        tree.train(bootstrap_features, bootstrap_labels);
        trees.push_back(std::move(tree));
    }
}

int RandomForest::predict(const std::vector<int>& feature_vector) const {
    if (trees.empty()) {
        return -1; // Or throw an exception
    }

    // Aggregate predictions from all trees (voting)
    std::map<int, int> votes;
    for (const auto& tree : trees) {
        auto prediction_map = tree.predict(feature_vector);
        if (prediction_map.empty()) continue;

        // Find the class with the highest probability for this tree
        int best_class = -1;
        double max_prob = -1.0;
        for (const auto& pair : prediction_map) {
            if (pair.second > max_prob) {
                max_prob = pair.second;
                best_class = pair.first;
            }
        }
        if (best_class != -1) {
            votes[best_class]++;
        }
    }

    if (votes.empty()) {
        return -1; // No tree could make a prediction
    }

    // Find the class with the most votes
    int final_prediction = -1;
    int max_votes = -1;
    for (const auto& pair : votes) {
        if (pair.second > max_votes) {
            max_votes = pair.second;
            final_prediction = pair.first;
        }
    }

    return final_prediction;
}

} // namespace forest_go