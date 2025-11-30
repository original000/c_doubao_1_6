#include "SudokuSolver.h"
#include <iostream>
#include <iomanip>

SudokuSolver::SudokuSolver() {
    // 初始化数独板为全0
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            board[i][j] = 0;
        }
    }
}

void SudokuSolver::printBoard() const {
    std::cout << "┌─────────┬─────────┬─────────┐\n";
    for (int i = 0; i < 9; i++) {
        std::cout << "│ ";
        for (int j = 0; j < 9; j++) {
            if (board[i][j] == 0) {
                std::cout << ". ";
            } else {
                std::cout << board[i][j] << " ";
            }
            if ((j + 1) % 3 == 0) {
                std::cout << "│ ";
            }
        }
        std::cout << "\n";
        if ((i + 1) % 3 == 0) {
            std::cout << "├─────────┼─────────┼─────────┤\n";
        }
    }
    std::cout << "└─────────┴─────────┴─────────┘\n";
}

bool SudokuSolver::isSafe(int row, int col, int num) const {
    // 检查行
    for (int x = 0; x < 9; x++) {
        if (board[row][x] == num) {
            return false;
        }
    }
    
    // 检查列
    for (int x = 0; x < 9; x++) {
        if (board[x][col] == num) {
            return false;
        }
    }
    
    // 检查3x3宫
    int startRow = row - row % 3;
    int startCol = col - col % 3;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i + startRow][j + startCol] == num) {
                return false;
            }
        }
    }
    
    return true;
}

bool SudokuSolver::solveSudokuUtil() {
    int row, col;
    bool isEmpty = false;
    
    // 找到第一个空格
    for (row = 0; row < 9; row++) {
        for (col = 0; col < 9; col++) {
            if (board[row][col] == 0) {
                isEmpty = true;
                break;
            }
        }
        if (isEmpty) {
            break;
        }
    }
    
    // 没有空格，求解完成
    if (!isEmpty) {
        return true;
    }
    
    // 尝试填入1-9
    for (int num = 1; num <= 9; num++) {
        if (isSafe(row, col, num)) {
            board[row][col] = num;
            
            if (solveSudokuUtil()) {
                return true;
            }
            
            // 回溯
            board[row][col] = 0;
        }
    }
    
    return false;
}

bool SudokuSolver::solveSudoku() {
    return solveSudokuUtil();
}

void SudokuSolver::countSolutionsUtil(int &count) {
    int row, col;
    bool isEmpty = false;
    
    // 找到第一个空格
    for (row = 0; row < 9; row++) {
        for (col = 0; col < 9; col++) {
            if (board[row][col] == 0) {
                isEmpty = true;
                break;
            }
        }
        if (isEmpty) {
            break;
        }
    }
    
    // 没有空格，找到一个解
    if (!isEmpty) {
        count++;
        return;
    }
    
    // 尝试填入1-9
    for (int num = 1; num <= 9; num++) {
        if (isSafe(row, col, num)) {
            board[row][col] = num;
            countSolutionsUtil(count);
            board[row][col] = 0;
            
            // 优化：如果已经找到2个解，可以提前返回
            if (count >= 2) {
                return;
            }
        }
    }
}

int SudokuSolver::countSolutions() {
    int count = 0;
    countSolutionsUtil(count);
    return count;
}

void SudokuSolver::setBoard(const int inputBoard[9][9]) {
    for (int i = 0; i < 9; i++) {
        for (int j = 0; j < 9; j++) {
            board[i][j] = inputBoard[i][j];
        }
    }
}

bool SudokuSolver::inputBoard() {
    std::cout << "请输入9行，每行9个数字（空格分隔，0表示空）：" << std::endl;
    
    for (int i = 0; i < 9; i++) {
        bool validInput = false;
        while (!validInput) {
            std::cout << "第" << (i + 1) << "行：";
            validInput = true;
            
            for (int j = 0; j < 9; j++) {
                if (!(std::cin >> board[i][j])) {
                    // 输入非法，清除错误状态并重新输入
                    std::cin.clear();
                    std::string dummy;
                    std::getline(std::cin, dummy);
                    std::cout << "输入格式错误，请重新输入该行！" << std::endl;
                    validInput = false;
                    break;
                }
                // 检查数字范围
                if (board[i][j] < 0 || board[i][j] > 9) {
                    std::cout << "数字必须在0-9之间，请重新输入该行！" << std::endl;
                    std::cin.clear();
                    std::string dummy;
                    std::getline(std::cin, dummy);
                    validInput = false;
                    break;
                }
            }
        }
    }
    
    return true;
}