#include<iostream>
using namespace std;

int partition(int arr[],int start,int end)
{
    int idx=start-1,pivot=arr[end];
    for(int i=start;i<end;i++)
    {
        if (arr[i]<=pivot)
        {
            idx++;
            swap(arr[i],arr[idx]);
        }
    }
    idx++;
    swap(arr[idx],arr[end]);
    return idx;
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