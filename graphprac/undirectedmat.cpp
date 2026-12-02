#include<iostream>
using namespace std;
const int INF=999;
class Graph
{
    int** matrix;
    int V;
    void BFShelper(bool visited[],int start)
    {
        int queue[V],front=0,rear=0;
        queue[rear++]=start;
        visited[start]=true;
        while(front<rear)
        {
            int u = queue[front];
            front++;
            cout<<u<<" ";
            for(int i=0;i<V;i++)
            {
                if(matrix[u][i]!=0&&!visited[i]) 
                {
                    queue[rear++]=i;
                    visited[i]=true;
                }
            }
        }
    }
    void DFSHelper(int current,bool visited[])
    {
        int u = current;
        visited[current]=true;
        cout<<u<<" ";
        for(int v=0;v<V;v++)
        {
            if(matrix[u][v]!=0&&!visited[v]) DFSHelper(v,visited);
        }
    }
    bool cycleHelper(int u,int parent,bool visited[])
    {
        visited[u]=true;
        for(int v=0;v<V;v++)
        {
            if(matrix[u][v]!=0)
            {
                if(!visited[v])
                {
                    if(cycleHelper(v,u,visited)) return true;
                }
                else if(v!=parent) return true;
            }
        }
        return false;
    }
    int minindex(int dist[],bool visited[])
    {
        int min=INF;int idx=-1;
        for(int v=0;v<V;v++)
        {
            if(!visited[v])
            {
                if(dist[v]<min) 
                {
                    min = dist[v];
                    idx = v;
                }
            }
        }
        return idx;
    }
    public:
    Graph(int vertices):V(vertices){
        matrix = new int*[V];
        for(int i=0;i<V;i++) 
        {
            matrix[i]=new int[V];
            for(int j=0;j<V;j++) matrix[i][j]=0;
        }
    }
    void addedge(int src,int dest,int weight)
    {
        matrix[src][dest]=weight;
        matrix[dest][src]=weight;
    }
    void display()
    {
        for(int i=0;i<V;i++)
        {
            cout<<i<<": ";
            for(int j=0;j<V;j++)
            {   
                cout<<j<<": "<<matrix[i][j]<<" ";
            }
            cout<<endl;
        }
    }
    void BFS(int start)
    {
        bool visited[V];
        for(int i=0;i<V;i++) visited[i]=false;
        BFShelper(visited,start);
    }
    void DFS(int start)
    {
        bool visited[V];
        for(int i=0;i<V;i++) visited[i]=false;
        DFSHelper(start,visited);
    }
    //only works for undirected
    bool hascycle(int start)
    {
        bool visited[V];
        for(int i=0;i<V;i++) visited[i]=false;
        return cycleHelper(start,-1,visited);
    }
    void djikstra(int src)
    {
        int dist[V];bool done[V];
        for(int i=0;i<V;i++)
        {
            dist[i]=INF;
            done[i]=false;
        }
        dist[src]=0;
        for(int count=0;count<V-1;count++)
        {
            int u = minindex(dist,done);
            if(u==-1)break;
            done[u]=true;
            for(int v=0;v<V;v++)
            {
                if(!done[v]&&matrix[u][v]!=0&&dist[u]+matrix[u][v]<dist[v]) dist[v]=dist[u]+matrix[u][v];
            }
        }
        cout << "Vertex Distance from " << src << endl;
        for (int i = 0; i < V; i++)
        cout << " " << i << " " << dist[i] << endl;
        
    }
    void primMST()
    {
        int key[V];
        int parent[V];
        bool inMST[V];
        for(int i=0;i<V;i++)
        {
            key[i]=INF;
            inMST[i]=false;
        }
        parent[0]=-1;
        key[0]=0;
        for(int count=0;count<V-1;count++)
        {
            int u=-1;
            for(int v=0;v<V;v++)
            {
                if(!inMST[v]&&(u==-1||key[v]<key[u])) u=v;
                
            }
            inMST[u]=true;
            for(int v=0;v<V;v++)
            {
                if(matrix[u][v]!=0&&!inMST[v]&&matrix[u][v]<key[v])
                {
                    key[v]=matrix[u][v];
                    parent[v]=u;
                }
            }
        }
        int total = 0;
        cout << "Edge Weight" << endl;
        for (int i = 1; i < V; i++) {
        cout << parent[i] << " - " << i << " " << matrix[i][parent[i]] << endl;
        total += matrix[i][parent[i]];
        }
        cout << "Total weight of MST = " << total << endl;
            }
};
int main()
{
    Graph g(4);
    g.addedge(1,2,19);
    g.addedge(3,0,22);
    g.addedge(1,3,15);
    g.addedge(0,2,10);
    g.addedge(0,3,9);
    // g.BFS(0);
    // g.DFS(3);
    // g.djikstra(0);
    g.primMST();
}