#include<iostream>
#include<cmath>
using namespace std;

const int MAX = 50;
const double PI = 3.14159265358979;

double angle[MAX];
int chosen[MAX], best[MAX];
int m, n;
double R, bestMin = -1;

double distance(int a,int b)
{
    double x1 = (R*cos(angle[a]*PI/180)),y1 = (R*sin(angle[a]*PI/180));
    double x2 = (R*cos(angle[b]*PI/180)),y2 = (R*sin(angle[b]*PI/180));
    return sqrt((x2-x1)*(x2-x1)+(y2-y1)*(y2-y1));
}

void solve(int count,int start,double curMin)
{
    if(curMin<=bestMin) return;
    if(count==n)
    {
        bestMin=curMin;
        for(int i=0;i<count;i++)
        {
            
            best[i]=chosen[i];
        }
        return;
    }
    for(int s=start;s<m;s++)
    {
        double newMin=curMin;
        for(int i=0;i<count;i++)
        {
            double dist = distance(chosen[i],s);
            if(dist<newMin) newMin=dist;
        }
        chosen[count]=s;
        solve(count+1,s+1,newMin);
    }
}

int main()
{
  
    R = 10;
    m = 8;
    double input[] = {0, 45, 90, 135, 180, 225, 270, 315};
    for (int i = 0; i < m; i++) angle[i] = input[i];
    n = 4;

    solve(0, 0, 1e9);

    cout << "Best angles: ";
    for (int i = 0; i < n; i++) cout << angle[best[i]] << " ";
    cout << "\nLargest minimum distance: " << bestMin << "\n";
    return 0;

}

