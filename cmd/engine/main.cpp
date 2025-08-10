#include <iostream>
#include <string>
#include <vector>
#include <limits>

#include "board/board.h"
#include "features/feature_extractor.h"
#include "forest/random_forest.h"
#include "transform/transformer.h"

void clear_console() {
#ifdef _WIN32
    system("cls");
#else
    std::cout << "\033[2J\033[1;1H";
#endif
}

int main() {
    const int BOARD_SIZE = 9;
    forest_go::RandomForest forest;
    try {
        forest.load("forest_model");
    } catch (const std::exception& e) {
        std::cerr << "Error: Could not load model from './forest_model'." << std::endl;
        std::cerr << "Please run the 'train' executable first to generate the model." << std::endl;
        return 1;
    }

    forest_go::Player human_player;
    std::cout << "Choose your color (B/W): ";
    char choice;
    std::cin >> choice;
    human_player = (choice == 'B' || choice == 'b') ? forest_go::Player::BLACK : forest_go::Player::WHITE;

    forest_go::Board board(BOARD_SIZE);
    forest_go::Player current_player = forest_go::Player::BLACK;
    int consecutive_passes = 0;

    while (consecutive_passes < 2) {
        clear_console();
        board.display();
        std::cout << "\nCurrent turn: " << (current_player == forest_go::Player::BLACK ? "Black (X)" : "White (O)") << std::endl;

        forest_go::Move move;
        bool move_made = false;

        if (current_player == human_player) {
            // Human's turn
            while (!move_made) {
                std::cout << "Enter your move as x,y (e.g., 4,4), or type 'pass': ";
                std::string input;
                std::cin >> input;
                if (input == "pass") {
                    move = {current_player, -1, -1};
                    board.place_stone(move);
                    move_made = true;
                } else {
                    try {
                        size_t comma_pos = input.find(',');
                        int x = std::stoi(input.substr(0, comma_pos)) - 1;
                        int y = std::stoi(input.substr(comma_pos + 1)) - 1;
                        move = {current_player, x, y};
                        board.place_stone(move);
                        move_made = true;
                    } catch (const std::exception& e) {
                        std::cout << "Invalid move: " << e.what() << " Please try again." << std::endl;
                    }
                }
            }
        } else {
            // AI's turn
            std::cout << "AI is thinking..." << std::endl;
            
            // Get both the normalized features and the transform ID used to create them.
            auto [features, transform_id] = forest_go::FeatureExtractor::extract_features(board);
            int predicted_label = forest.predict(features);
            
            // The prediction is in the CANONICAL space. We must apply the inverse transform.
            if (predicted_label == BOARD_SIZE * BOARD_SIZE) { // Pass
                move = {current_player, -1, -1};
            } else {
                int canonical_x = predicted_label % BOARD_SIZE;
                int canonical_y = predicted_label / BOARD_SIZE;
                auto real_coords = forest_go::Transformer::apply_inverse_transform(canonical_x, canonical_y, BOARD_SIZE, transform_id);
                move = {current_player, real_coords.first, real_coords.second};
            }
            
            try {
                board.place_stone(move);
                std::cout << "AI plays at " << move.x + 1 << "," << move.y + 1 << std::endl;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get(); // Pause to see AI move
            } catch (const std::exception& e) {
                std::cout << "AI chose an illegal move (" << e.what() << "). Passing instead." << std::endl;
                move = {current_player, -1, -1}; // Pass if predicted move is illegal
                board.place_stone(move);
            }
        }

        if (move.is_pass()) {
            consecutive_passes++;
        } else {
            consecutive_passes = 0;
        }

        current_player = (current_player == forest_go::Player::BLACK) ? forest_go::Player::WHITE : forest_go::Player::BLACK;
    }

    clear_console();
    board.display();
    std::cout << "\nGame over. Two consecutive passes." << std::endl;

    return 0;
}
