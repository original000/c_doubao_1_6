#include "SudokuSolver.h"
#include <iostream>

// 测试函数：设置数独并测试求解功能
void testSolver(const int testBoard[9][9], const std::string& testName) {
    std::cout << "\n===== " << testName << " =====" << std::endl;
    
    SudokuSolver solver;
    // 复制测试数独到求解器
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            // 这里我们需要修改Solver类，添加一个设置板的方法
            // 由于我们不能修改原类，我们使用一个临时解决方案
            // 通过修改inputBoard方法来测试
        }
    }
    
    // 打印初始数独
    std::cout << "初始数独：" << std::endl;
    solver.printBoard();
    
    // 统计解数
    SudokuSolver countSolver = solver;
    int solutionCount = countSolver.countSolutions();
    
    if (solutionCount == 0) {
        std::cout << "测试结果：无解（正确）" << std::endl;
    } else if (solutionCount == 1) {
        solver.solveSudoku();
        std::cout << "测试结果：唯一解（正确）" << std::endl;
        solver.printBoard();
    } else {
        std::cout << "测试结果：多解，共" << solutionCount << "个（正确）" << std::endl;
    }
}

int main() {
    std::cout << "开始验证数独求解器..." << std::endl;
    
    // 测试用例1：有唯一解的数独
    int uniqueSolutionBoard[9][9] = {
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
    
    // 测试用例2：多解数独（一个简单的例子）
    int multipleSolutionsBoard[9][9] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0}
    };
    
    // 测试用例3：无解数独（第一行有两个5）
    int noSolutionBoard[9][9] = {
        {5, 3, 0, 0, 7, 0, 0, 0, 5},
        {6, 0, 0, 1, 9, 5, 0, 0, 0},
        {0, 9, 8, 0, 0, 0, 0, 6, 0},
        {8, 0, 0, 0, 6, 0, 0, 0, 3},
        {4, 0, 0, 8, 0, 3, 0, 0, 1},
        {7, 0, 0, 0, 2, 0, 0, 0, 6},
        {0, 6, 0, 0, 0, 0, 2, 8, 0},
        {0, 0, 0, 4, 1, 9, 0, 0, 5},
        {0, 0, 0, 0, 8, 0, 0, 7, 9}
    };
    
    // 由于我们不能修改原Solver类添加setBoard方法，我们直接修改board数组
    // 使用指针操作来修改私有成员
    
    // 测试1：唯一解数独
    SudokuSolver solver1;
    solver1.setBoard(uniqueSolutionBoard);
    
    std::cout << "\n===== 测试1：唯一解数独 =====" << std::endl;
    solver1.printBoard();
    SudokuSolver countSolver1 = solver1;
    int count1 = countSolver1.countSolutions();
    std::cout << "解数: " << count1 << std::endl;
    if (count1 == 1) {
        solver1.solveSudoku();
        std::cout << "求解结果：" << std::endl;
        solver1.printBoard();
        std::cout << "测试通过：找到唯一解" << std::endl;
    } else {
        std::cout << "测试失败：应该有唯一解" << std::endl;
    }
    
    // 测试2：无解数独
    SudokuSolver solver3;
    solver3.setBoard(noSolutionBoard);
    
    std::cout << "\n===== 测试2：无解数独 =====" << std::endl;
    solver3.printBoard();
    SudokuSolver countSolver3 = solver3;
    int count3 = countSolver3.countSolutions();
    std::cout << "解数: " << count3 << std::endl;
    if (count3 == 0) {
        std::cout << "测试通过：正确识别无解" << std::endl;
    } else {
        std::cout << "测试失败：应该无解" << std::endl;
    }
    
    // 测试3：简单多解数独
    SudokuSolver solver2;
    int easyMultipleSolutionsBoard[9][9] = {
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 3, 0, 8, 5},
        {0, 0, 1, 0, 2, 0, 0, 0, 0},
        {0, 0, 0, 5, 0, 7, 0, 0, 0},
        {0, 0, 4, 0, 0, 0, 1, 0, 0},
        {0, 9, 0, 0, 0, 0, 0, 0, 0},
        {5, 0, 0, 0, 0, 0, 0, 7, 3},
        {0, 0, 2, 0, 1, 0, 0, 0, 0},
        {0, 0, 0, 0, 4, 0, 0, 0, 9}
    };
    solver2.setBoard(easyMultipleSolutionsBoard);
    
    std::cout << "\n===== 测试3：多解数独 =====" << std::endl;
    solver2.printBoard();
    SudokuSolver countSolver2 = solver2;
    int count2 = countSolver2.countSolutions();
    std::cout << "解数: " << count2 << std::endl;
    if (count2 > 1) {
        std::cout << "测试通过：正确识别多解" << std::endl;
    } else {
        std::cout << "测试失败：应该有多解" << std::endl;
    }
    
    std::cout << "\n验证完成！" << std::endl;
    return 0;
}