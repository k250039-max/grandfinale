#include<iostream>
using namespace std;
const int INF=999;
class Node
{
    public:
    int dest;
    int weight;
    Node* next;
    Node(int d, int w):dest(d),weight(w),next(NULL){}
};

class Graph
{
    Node** list;
    int V;
    void DFSHelper(int src,bool visited[])
    {
        visited[src]=true;
        cout<<src<<" ";
        for(Node* cur = list[src];cur!=NULL;cur=cur->next)
        {
            if(!visited[cur->dest])
            {
                visited[cur->dest]=true;
                DFSHelper(cur->dest,visited);
            }
        }
    }
    int findmin(int dist[],bool done[])
    {
        int min = INF,idx=-1;
        for(int i=0;i<V;i++)
        {
            if(!done[i]&&(idx==-1||dist[i]<min))
            {
                min=dist[i];
                idx=i;
            }
        }
        return idx;
    }
    public:
    Graph(int v):V(v)
    {
        list = new Node*[V]();
    }
    void addedge(int src,int dest,int w)
    {
        Node* newnode = new Node(dest,w);
        newnode->next=list[src];
        list[src]=newnode;
    }
    void BFS(int start)
    {
        bool visited[V];
        for(int i=0;i<V;i++) visited[i]=false;
        int queue[V],front=0,rear=0;
        queue[rear++]=list[start]->dest;
        while(front<rear)
        {
            int u=queue[front];
            visited[u]=true;
            front++;
            cout<<u<<" ";
            for(Node* cur = list[u];cur!=NULL;cur=cur->next)
            {
                if(!visited[cur->dest]) 
                {
                    queue[rear++] = cur->dest;
                    visited[cur->dest]=true;
                }
            }   
        }
    }
    void DFS(int start)
    {
        bool visited[V];
        for(int i=0;i<V;i++)visited[i]=false;
        DFSHelper(start,visited);
    }
    void djikstra(int src)
    {
        int distance[V];bool done[V];
        for(int i=0;i<V;i++)
        {
            distance[i]=INF;
            done[i]=false;
        }
        distance[src]=0;
        for(int count=0;count<V-1;count++)
        {
            int u = findmin(distance,done);
            done[u]=true;
            for(Node* cur=list[u];cur!=NULL;cur=cur->next)
            {
                if(!done[cur->dest]&&distance[cur->dest]>distance[u]+cur->weight) distance[cur->dest]=distance[u]+cur->weight;
            }

        }
           for (int i = 0; i < V; i++) {
            cout << src << " -> " << i << ": ";
            if (distance[i] == INF) cout << "unreachable" << endl;
            else cout << distance[i] << endl;
        }
    }

};