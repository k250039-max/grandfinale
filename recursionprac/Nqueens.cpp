#include <iostream>
using namespace std;

const int MAX = 20;
int board[MAX][MAX];
int n, solutions = 0;

bool isSafe(int row, int col) {
    for (int i = 0; i < row; i++)
        if (board[i][col]) return false;
    for (int i = row - 1, j = col - 1; i >= 0 && j >= 0; i--, j--)
        if (board[i][j]) return false;
    for (int i = row - 1, j = col + 1; i >= 0 && j < n; i--, j++)
        if (board[i][j]) return false;
    return true;
}

void printBoard() {
    cout << "Solution " << ++solutions << ":\n";
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++)
            cout << (board[i][j] ? "Q " : ". ");
        cout << "\n";
    }
    cout << "\n";
}

void solve(int row) {
    if (row == n) {
        printBoard();
        return;
    }
    for (int col = 0; col < n; col++) {
        if (isSafe(row, col)) {
            board[row][col] = 1;     // place
            solve(row + 1);
            board[row][col] = 0;     // backtrack
        }
    }
}

int main() {
    cout << "Enter N: ";
    cin >> n;
    solve(0);
    if (solutions == 0) cout << "No solution exists.\n";
    else cout << "Total solutions: " << solutions << "\n";
    return 0;
}