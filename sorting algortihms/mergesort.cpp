#include<iostream>
using namespace std;

void merge(int arr[],int start,int mid,int end)
{
    int temp[100];
    int n=0;
    int i=start,j=mid+1;
    while(i<=mid&&j<=end)
    {
        if(arr[i]>arr[j])
        {
            temp[n]=arr[i];
            i++;
        }
        else
        {
            temp[n]=arr[j];
            j++;
        }
        n++;
    }
    while(i<=mid)
    {
        temp[n]=arr[i];
        i++;
        n++;
    }
    while(j<=end)
    {
        temp[n]=arr[j];
        j++;
        n++;
    }
    for(int idx=0;idx<=n;idx++)
    {
        arr[idx+start]=temp[idx];
    }
}
void mergesort(int arr[],int start,int end)
{
    if(start<end)
    {
        int mid = (start+end)/2;
        mergesort(arr,start,mid);
        mergesort(arr,mid+1,end);

        merge(arr,start,mid,end);
    }
    return;
    
}