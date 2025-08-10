#include <iostream>

// Declare test functions from other test files.
// This allows us to have multiple test files and one main runner.
void test_sgf_parser();
void test_board();

int main() {
    std::cout << "Running all tests..." << std::endl;
    
    // Call all test suites
    test_sgf_parser();
    test_board();
    // Add calls to other test suites here in the future

    std::cout << "\nAll tests passed successfully!" << std::endl;
    
    return 0;
}
