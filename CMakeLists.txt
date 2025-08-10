cmake_minimum_required(VERSION 3.10)
project(ForestGo CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Library --- 
# This will contain all our core logic (SGF, board, forest, etc.)
add_library(forestgo_lib
    src/sgf/sgf_parser.cpp
    src/board/board.cpp
    src/features/feature_extractor.cpp
    src/forest/decision_tree.cpp
    src/forest/random_forest.cpp
    src/transform/transformer.cpp
    # Add other source files here as they are created:
    # src/board/board.cpp
    # src/features/feature_extractor.cpp
    # src/forest/decision_tree.cpp
    # src/forest/random_forest.cpp
)

# Make the "src" directory available for #include <...>
# This allows includes like #include "sgf/sgf_parser.h"
target_include_directories(forestgo_lib PUBLIC src)


# --- Main Executables ---
add_executable(train cmd/train/main.cpp)
target_link_libraries(train PRIVATE forestgo_lib)

add_executable(engine cmd/engine/main.cpp)
target_link_libraries(engine PRIVATE forestgo_lib)
