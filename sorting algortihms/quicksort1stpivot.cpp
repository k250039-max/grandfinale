#include<iostream>
using namespace std;

int partition(int arr[],int start,int end)
{
    int pivot = arr[start],i=start+1,j=end;
    while(i<=j)
    {
        while(i<=end&&arr[i]<=pivot) i++;
        while(j<=start&&arr[j]>pivot) j--;
        if(i<j) swap(arr[i],arr[j]);
    }
    swap(arr[start],arr[j]);
    return j;
}

void QuickSort(int arr[],int start,int end)
{
    if(start<end)
    {
        int pivotIdx=partition(arr,start,end);
        QuickSort(arr,start,pivotIdx-1);
        QuickSort(arr,pivotIdx+1,end);
    }
    return;

}