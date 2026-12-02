#include<iostream>
using namespace std;
const int n = 5;
int board[n][n];
int solutions = 0;

bool issafe(int r,int c)
{
    if(board[r][c]==0) return false;
    for(int i=0;i<r;i++) if(board[i][c]==2) return false;
    for(int i=r-1,j=c-1;i>=0&&j>=0;i--,j--) if(board[i][j]==2) return false;
    for(int i=r-1,j=c+1;i>=0&&j<n;i--,j++) if(board[i][j]==2) return false;
    return true;
}

void printboard()
{
    for(int i=0;i<n;i++)
    {
        for(int j=0;j<n;j++)
        {
            if(board[i][j]==0) cout<<"X ";
            if(board[i][j]==1) cout<<". ";
            if(board[i][j]==2) cout<<"Q ";
        }
        cout<<endl;
    }
    cout<<endl;
}

void solve(int row) {
    if (row == n) {
        solutions++;
        printboard();
        return;
    }
    for (int col = 0; col < n; col++) {
        if (issafe(row, col)) {
            board[row][col] = 2;     // place
            solve(row + 1);
            board[row][col] = 1;     // backtrack
        }
    }
}

int main()
{
    for(int i=0;i<n;i++)
        for(int j=0;j<n;j++)
            board[i][j]=1;

    board[0][0]=0;      // blocked cells
    board[2][2]=0;

    solve(0);
    cout<<"Total arrangements: "<<solutions<<endl;
    return 0;
}