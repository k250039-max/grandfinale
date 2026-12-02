#include<iostream>
using namespace std;
int getmax(int arr[],int n)
{
    int max=arr[0];
    for(int i=0;i<n;i++)
    {
        if(arr[i]>max) max=arr[i];
    }
    return max;
}
void counting_sort(int arr[],int n,int place)
{
    int output[100];
    int count[10]={0};

    for(int i=0;i<n;i++)
    {
        int digit = (arr[i]/place)%10;
        count[digit]++;
    }
    for(int i=1;i<10;i++)
    {
        count[i]+=count[i-1];
    }
    for(int i=n-1;i>=0;i--)
    {
        int digit=(arr[i]/place)%10;
        output[count[digit]-1]=arr[i];
        count[digit]--;
    }
    for(int i=0;i<n;i++) arr[i]=output[i];
}

void radixsort(int arr[],int n)
{
    int max=getmax(arr,n);
    for(int place=1;max/place>0;place*=10)
    {
        counting_sort(arr,n,place);
    }
}
