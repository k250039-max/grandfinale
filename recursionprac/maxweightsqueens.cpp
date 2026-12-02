#include<iostream>
using namespace std;
const int n = 4;
int weight[n][n];
int chosen[n], best[n];
int bestSum = -1;

bool issafe(int r,int c)
{
    for(int i=0;i<r;i++)
    {
        if(chosen[i]==c) return false;                           // same column
        if(chosen[i]-c==i-r || chosen[i]-c==r-i) return false;   // diagonals
    }
    return true;
}

void solve(int row,int sum)
{
    if(row==n)
    {
        if(sum>bestSum)
        {
            bestSum=sum;
            for(int i=0;i<n;i++) best[i]=chosen[i];
        }
        return;
    }
    for(int col=0;col<n;col++)
    {
        if(issafe(row,col))
        {
            chosen[row]=col;                          // place
            solve(row+1,sum+weight[row][col]);
        }                                             // backtrack: overwritten next loop
    }
}

int main()
{
    int input[4][4]={{5,1,3,2},
                     {2,6,1,4},
                     {3,2,7,1},
                     {4,3,2,8}};
    for(int i=0;i<n;i++)
        for(int j=0;j<n;j++)
            weight[i][j]=input[i][j];

    solve(0,0);

    if(bestSum==-1) cout<<"No solution\n";
    else
    {
        cout<<"Maximum weight: "<<bestSum<<endl;
        cout<<"Columns: ";
        for(int i=0;i<n;i++) cout<<best[i]<<" ";
        cout<<endl;
    }
    return 0;
}