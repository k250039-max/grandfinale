#include <iostream>
using namespace std;

const int MAX = 20;
int maze[MAX][MAX];
int visited[MAX][MAX];
char path[MAX * MAX];
int n, pathCount = 0;

bool isSafe(int r, int c) {
    return r >= 0 && c >= 0 && r < n && c < n &&
           maze[r][c] == 1 && !visited[r][c];
}

void solve(int r, int c, int len) {
    if (r == n - 1 && c == n - 1) {
        path[len] = '\0';
        cout << path << "\n";
        pathCount++;
        return;
    }

    visited[r][c] = 1;                // mark

    // Down
    if (isSafe(r + 1, c)) {
        path[len] = 'D';
        solve(r + 1, c, len + 1);
    }
    // Left
    if (isSafe(r, c - 1)) {
        path[len] = 'L';
        solve(r, c - 1, len + 1);
    }
    // Right
    if (isSafe(r, c + 1)) {
        path[len] = 'R';
        solve(r, c + 1, len + 1);
    }
    // Up
    if (isSafe(r - 1, c)) {
        path[len] = 'U';
        solve(r - 1, c, len + 1);
    }

    visited[r][c] = 0;                // backtrack
}

int main() {
    cout << "Enter N: ";
    cin >> n;
    cout << "Enter maze (1 = open, 0 = blocked):\n";
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            cin >> maze[i][j];

    cout << "Paths:\n";
    if (maze[0][0] == 1 && maze[n - 1][n - 1] == 1)
        solve(0, 0, 0);

    if (pathCount == 0) cout << "No path found.\n";
    return 0;
}