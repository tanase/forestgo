#include <iostream>
#include <string>
#include <vector>
#include "sgf/sgf_parser.h"
#include "board/board.h"

void clear_console() {
#ifdef _WIN32
    system("cls");
#else
    // ANSI escape code to clear screen and move cursor to top-left
    std::cout << "\033[2J\033[1;1H";
#endif
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <path_to_sgf_file>" << std::endl;
        return 1;
    }

    std::string file_path = argv[1];
    forest_go::GameRecord game_record;

    try {
        game_record = forest_go::SGFParser::parse(file_path);
    } catch (const std::exception& e) {
        std::cerr << "Error parsing SGF file: " << e.what() << std::endl;
        return 1;
    }

    forest_go::Board board(game_record.board_size);

    for (size_t i = 0; i < game_record.moves.size(); ++i) {
        const auto& move = game_record.moves[i];
        
        clear_console();
        std::cout << "File: " << file_path << std::endl;
        std::cout << "Move " << i + 1 << " / " << game_record.moves.size() << std::endl;
        std::cout << "Player: " << (move.player == forest_go::Player::BLACK ? "Black" : "White");
        if (move.is_pass()) {
            std::cout << " passes." << std::endl;
        } else {
            std::cout << " plays at (" << (char)('A' + move.x) << ", " << (game_record.board_size - move.y) << ")" << std::endl;
        }
        std::cout << "------------------------------------" << std::endl;

        try {
            board.place_stone(move);
        } catch (const std::exception& e) {
            std::cerr << "\nError placing stone: " << e.what() << std::endl;
            std::cerr << "Skipping remaining moves." << std::endl;
            break;
        }

        board.display();

        if (i < game_record.moves.size() - 1) {
            std::cout << "\nPress Enter to continue to the next move...";
            std::cin.get();
        }
    }

    std::cout << "\nEnd of game record." << std::endl;

    return 0;
}