#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <glob.h>

#include "sgf/sgf_parser.h"
#include "board/board.h"
#include "features/feature_extractor.h"
#include "forest/random_forest.h"
#include "transform/transformer.h"

// Helper function to get all SGF file paths
std::vector<std::string> glob_files(const std::string& pattern) {
    glob_t glob_result;
    glob(pattern.c_str(), GLOB_TILDE, NULL, &glob_result);
    std::vector<std::string> files;
    for(unsigned int i=0; i<glob_result.gl_pathc; ++i) {
        files.push_back(std::string(glob_result.gl_pathv[i]));
    }
    globfree(&glob_result);
    return files;
}

int main(int argc, char* argv[]) {
    bool fast_mode = false;
    int num_trees = 20; // Default number of trees

    // --- Argument Parsing ---
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "fast") {
            fast_mode = true;
        } else if (arg == "--trees") {
            if (i + 1 < argc) { // Make sure a value follows the flag
                try {
                    num_trees = std::stoi(argv[++i]);
                } catch (const std::exception& e) {
                    std::cerr << "Error: Invalid number for --trees argument." << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Error: --trees argument requires a number." << std::endl;
                return 1;
            }
        }
    }

    if (fast_mode) {
        std::cout << "== FAST MODE ENABLED: Using 10% of data. ==" << std::endl;
    }
    std::cout << "Setting number of trees to: " << num_trees << std::endl;

    std::cout << "Starting Go AI training process..." << std::endl;

    // 1. Get all SGF files
    auto all_files = glob_files("../data/go9_20191104_200x300/*.sgf");
    if (all_files.empty()) {
        std::cerr << "Error: No SGF files found. Check the path in train/main.cpp." << std::endl;
        return 1;
    }
    std::cout << "Found " << all_files.size() << " SGF files." << std::endl;

    if (fast_mode && all_files.size() > 10) {
        all_files.resize(all_files.size() / 10);
        std::cout << "== FAST MODE: Reduced file count to " << all_files.size() << " ==" << std::endl;
    }

    // 2. Split files into training and testing sets
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(all_files.begin(), all_files.end(), g);

    size_t train_size = all_files.size() * 0.8;
    std::vector<std::string> train_files(all_files.begin(), all_files.begin() + train_size);
    std::vector<std::string> test_files(all_files.begin() + train_size, all_files.end());
    std::cout << "Splitting into " << train_files.size() << " training files and " << test_files.size() << " testing files." << std::endl;

    // 3. Prepare training data (X: features, Y: labels)
    std::cout << "\nPreparing training data..." << std::endl;
    std::vector<std::vector<int>> all_features;
    std::vector<int> all_labels;

    for (const auto& file : train_files) {
        try {
            auto record = forest_go::SGFParser::parse(file);
            if (record.board_size != 9) continue;

            forest_go::Board board(record.board_size);
            for (size_t i = 0; i < record.moves.size() - 1; ++i) {
                board.place_stone(record.moves[i]);
                
                auto [features, transform_id] = forest_go::FeatureExtractor::extract_features(board);
                all_features.push_back(features);

                const auto& next_move = record.moves[i+1];
                int label;
                if (next_move.is_pass()) {
                    label = 81;
                } else {
                    auto transformed_coords = forest_go::Transformer::apply_transform(next_move.x, next_move.y, record.board_size, transform_id);
                    label = transformed_coords.second * record.board_size + transformed_coords.first;
                }
                all_labels.push_back(label);
            }
        } catch (const std::exception& e) {}
    }
    std::cout << "Generated " << all_features.size() << " training samples." << std::endl;

    // 4. Train the Random Forest
    std::cout << "\nTraining the Random Forest..." << std::endl;
    forest_go::RandomForest forest(num_trees, 15);
    forest.train(all_features, all_labels);
    std::cout << "Training complete." << std::endl;

    // 5. Evaluate the model on the test set
    std::cout << "\nEvaluating model on the test set..." << std::endl;
    int correct_predictions = 0;
    int total_predictions = 0;

    for (const auto& file : test_files) {
        try {
            auto record = forest_go::SGFParser::parse(file);
            if (record.board_size != 9) continue;

            forest_go::Board board(record.board_size);
            for (size_t i = 0; i < record.moves.size() - 1; ++i) {
                board.place_stone(record.moves[i]);
                
                auto [features, transform_id] = forest_go::FeatureExtractor::extract_features(board);
                int prediction = forest.predict(features);
                
                const auto& actual_move = record.moves[i+1];
                int actual_label;
                if (actual_move.is_pass()) {
                    actual_label = 81;
                } else {
                    auto transformed_coords = forest_go::Transformer::apply_transform(actual_move.x, actual_move.y, record.board_size, transform_id);
                    actual_label = transformed_coords.second * record.board_size + transformed_coords.first;
                }

                if (prediction == actual_label) {
                    correct_predictions++;
                }
                total_predictions++;
            }
        } catch (const std::exception& e) {}
    }

    if (total_predictions > 0) {
        double accuracy = static_cast<double>(correct_predictions) / total_predictions * 100.0;
        std::cout << "Evaluation complete." << std::endl;
        std::cout << "Test Accuracy: " << accuracy << "% (" << correct_predictions << "/" << total_predictions << ")" << std::endl;
    }

    // 6. Save the trained model
    std::cout << "\nSaving model to './forest_model'..." << std::endl;
    forest.save("forest_model");
    std::cout << "Model saved." << std::endl;

    return 0;
}