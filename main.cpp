#include "SudokuSolver.h"
#include <iostream>
#include <string>

int main() {
    while (true) {
        SudokuSolver solver;
        
        // 输入数独
        solver.inputBoard();
        
        // 打印输入的数独
        std::cout << "\n输入的数独：" << std::endl;
        solver.printBoard();
        
        // 创建临时求解器用于统计解数
        SudokuSolver countSolver = solver;
        int solutionCount = countSolver.countSolutions();
        
        if (solutionCount == 0) {
            std::cout << "\n该数独无解！" << std::endl;
        } else if (solutionCount == 1) {
            // 求解并打印唯一解
            solver.solveSudoku();
            std::cout << "\n找到唯一解：" << std::endl;
            solver.printBoard();
        } else {
            std::cout << "\n该数独有多解，共" << solutionCount << "个解！" << std::endl;
        }
        
        // 询问是否继续
        std::cout << "\n是否继续输入下一题？(y/n): ";
        char choice;
        std::cin >> choice;
        if (choice != 'y' && choice != 'Y') {
            break;
        }
        
        // 清除输入缓冲区
        std::cin.ignore();
    }
    
    std::cout << "感谢使用数独求解器！" << std::endl;
    return 0;
}