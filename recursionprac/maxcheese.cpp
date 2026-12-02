#include<iostream>
using namespace std;
const int MAX = 10;
char path[MAX*MAX], bestPath[MAX*MAX];
bool visited[MAX][MAX];
int grid[MAX][MAX];
int n, bestCheese = -1;

bool issafe(int r, int c)
{
    if (r < 0 || c < 0 || r >= n || c >= n || grid[r][c] == 0 || visited[r][c]) return false;
    return true;
}

void solve(int r, int c, int cheese, int len)
{
    if (grid[r][c] == 2) cheese++;              // collect cheese in this cell

    if (r == n-1 && c == n-1)
    {
        if (cheese > bestCheese)
        {
            bestCheese = cheese;
            path[len] = '\0';
            for (int i = 0; i <= len; i++) bestPath[i] = path[i];
        }
        return;
    }
    visited[r][c] = true;                       // mark
    if (issafe(r+1, c)) { path[len] = 'D'; solve(r+1, c, cheese, len+1); }
    if (issafe(r, c-1)) { path[len] = 'L'; solve(r, c-1, cheese, len+1); }
    if (issafe(r, c+1)) { path[len] = 'R'; solve(r, c+1, cheese, len+1); }
    if (issafe(r-1, c)) { path[len] = 'U'; solve(r-1, c, cheese, len+1); }
    visited[r][c] = false;                      // backtrack
}

int main()
{
    n = 4;
    int input[4][4] = {{1,2,0,1},
                       {1,1,2,1},
                       {2,0,1,2},
                       {1,1,1,1}};
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            grid[i][j] = input[i][j];

    if (grid[0][0] != 0) solve(0, 0, 0, 0);

    if (bestCheese == -1) cout << "No path\n";
    else cout << "Maximum cheese: " << bestCheese << "\nPath: " << bestPath << endl;
    return 0;
}