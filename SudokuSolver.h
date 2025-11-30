#ifndef SUDOKUSOLVER_H
#define SUDOKUSOLVER_H

#include <iostream>

class SudokuSolver {
private:
    int board[9][9];
    bool isSafe(int row, int col, int num) const;
    bool solveSudokuUtil();
    void countSolutionsUtil(int &count);

public:
    SudokuSolver();
    void printBoard() const;
    bool solveSudoku();
    int countSolutions();
    bool inputBoard();
    void setBoard(const int inputBoard[9][9]); // 添加设置数独板的方法
};

#endif // SUDOKUSOLVER_H