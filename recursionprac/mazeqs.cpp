#include<iostream>
using namespace std;
const int MAX = 10;
char path[MAX*MAX], bestPath[MAX*MAX];
bool visited[MAX][MAX];
int grid[MAX][MAX];
int n, bestcost = 999;

bool issafe(int r, int c, int curcost)
{
    if (r < 0 || c < 0 || r >= n || c >= n || grid[r][c] == 0 || visited[r][c]
        || curcost + grid[r][c] >= bestcost) return false;
    return true;
}

void solve(int r, int c, int curcost, int len)
{
    if (r == n-1 && c == n-1)
    {
        bestcost = curcost;                     // pruning guarantees it's better
        path[len] = '\0';
        for (int i = 0; i <= len; i++) bestPath[i] = path[i];
        return;
    }
    visited[r][c] = true;                       // mark
    if (issafe(r+1, c, curcost)) { path[len] = 'D'; solve(r+1, c, curcost + grid[r+1][c], len+1); }
    if (issafe(r, c+1, curcost)) { path[len] = 'R'; solve(r, c+1, curcost + grid[r][c+1], len+1); }
    if (issafe(r-1, c, curcost)) { path[len] = 'U'; solve(r-1, c, curcost + grid[r-1][c], len+1); }
    if (issafe(r, c-1, curcost)) { path[len] = 'L'; solve(r, c-1, curcost + grid[r][c-1], len+1); }
    visited[r][c] = false;                      // backtrack
}

int main()
{
    n = 3;
    int input[3][3] = {{1,3,1},{1,5,1},{4,2,1}};
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            grid[i][j] = input[i][j];

    if (grid[0][0] != 0) solve(0, 0, grid[0][0], 0);

    if (bestcost == 999) cout << "No path\n";
    else cout << "Path: " << bestPath << "\nMinimum cost: " << bestcost << endl;
    return 0;
}