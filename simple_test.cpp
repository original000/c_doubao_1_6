#include "SudokuSolver.h"
#include <iostream>

int main() {
    std::cout << "=== Testing Sudoku Solver ===" << std::endl;
    
    // Test 1: Valid Sudoku with unique solution
    int testBoard[9][9] = {
        {5, 3, 0, 0, 7, 0, 0, 0, 0},
        {6, 0, 0, 1, 9, 5, 0, 0, 0},
        {0, 9, 8, 0, 0, 0, 0, 6, 0},
        {8, 0, 0, 0, 6, 0, 0, 0, 3},
        {4, 0, 0, 8, 0, 3, 0, 0, 1},
        {7, 0, 0, 0, 2, 0, 0, 0, 6},
        {0, 6, 0, 0, 0, 0, 2, 8, 0},
        {0, 0, 0, 4, 1, 9, 0, 0, 5},
        {0, 0, 0, 0, 8, 0, 0, 7, 9}
    };
    
    SudokuSolver solver;
    solver.setBoard(testBoard);
    
    std::cout << "\nTest 1: Valid Sudoku with unique solution" << std::endl;
    
    // Count solutions first
    SudokuSolver countSolver = solver;
    int solutionCount = countSolver.countSolutions();
    std::cout << "Solution count: " << solutionCount << std::endl;
    
    if (solutionCount == 1) {
        std::cout << "PASS: Correctly identified unique solution" << std::endl;
        // Solve and check
        if (solver.solveSudoku()) {
            std::cout << "PASS: Successfully solved the sudoku" << std::endl;
        } else {
            std::cout << "FAIL: Failed to solve despite having a solution" << std::endl;
        }
    } else {
        std::cout << "FAIL: Should have exactly 1 solution" << std::endl;
    }
    
    // Test 2: Invalid Sudoku with conflicts
    int invalidBoard[9][9] = {
        {5, 3, 0, 0, 7, 0, 0, 0, 5},  // Two 5s in first row
        {6, 0, 0, 1, 9, 5, 0, 0, 0},
        {0, 9, 8, 0, 0, 0, 0, 6, 0},
        {8, 0, 0, 0, 6, 0, 0, 0, 3},
        {4, 0, 0, 8, 0, 3, 0, 0, 1},
        {7, 0, 0, 0, 2, 0, 0, 0, 6},
        {0, 6, 0, 0, 0, 0, 2, 8, 0},
        {0, 0, 0, 4, 1, 9, 0, 0, 5},
        {0, 0, 0, 0, 8, 0, 0, 7, 9}
    };
    
    SudokuSolver invalidSolver;
    invalidSolver.setBoard(invalidBoard);
    
    std::cout << "\nTest 2: Invalid Sudoku with conflicts" << std::endl;
    
    int invalidCount = invalidSolver.countSolutions();
    std::cout << "Solution count: " << invalidCount << std::endl;
    
    if (invalidCount == 0) {
        std::cout << "PASS: Correctly identified no solution" << std::endl;
    } else {
        std::cout << "FAIL: Should have 0 solutions" << std::endl;
    }
    
    // Test 3: Basic functionality test - we'll skip direct isSafe test as it's private
    
    std::cout << "\n=== Validation Complete ===" << std::endl;
    return 0;
}