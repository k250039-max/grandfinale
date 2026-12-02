#include<iostream>
using namespace std;

int partition(int arr[],int start,int end)
{
    int mid=(start+end)/2;
    int pivot=arr[mid];
    int i=start,j=end;
    while(i<j)
    {
        while(arr[i]<pivot)i++;
        while(arr[j]>pivot)j--;
        if(i<=j) {swap(arr[i],arr[j]);
        i++;j--;
        }
    }
    return i;
}