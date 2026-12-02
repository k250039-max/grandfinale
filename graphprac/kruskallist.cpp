#include<iostream>
const int MAXE = 5000;   // max number of links

int parentUF[MAXN];

int findSet(int x)
{
    if (parentUF[x] != x)
        parentUF[x] = findSet(parentUF[x]);   // path compression
    return parentUF[x];
}

void kruskal()
{
    int eu[MAXE], ev[MAXE], ew[MAXE];
    int E = 0;

    // collect each undirected edge once (u < v skips the reverse copy)
    for (int u = 0; u < N; u++)
        for (Node* p = list[u]; p != nullptr; p = p->next)
            if (u < p->dest && E < MAXE)
            {
                eu[E] = u;
                ev[E] = p->dest;
                ew[E] = p->w;
                E++;
            }

    // insertion sort edges by weight (no <algorithm> allowed)
    for (int i = 1; i < E; i++)
    {
        int tu = eu[i], tv = ev[i], tw = ew[i];
        int j = i - 1;
        while (j >= 0 && ew[j] > tw)
        {
            eu[j + 1] = eu[j];
            ev[j + 1] = ev[j];
            ew[j + 1] = ew[j];
            j--;
        }
        eu[j + 1] = tu;
        ev[j + 1] = tv;
        ew[j + 1] = tw;
    }

    for (int i = 0; i < N; i++)
        parentUF[i] = i;

    int total = 0, used = 0;
    cout << "\n--- Kruskal's MST ---\n";

    for (int i = 0; i < E; i++)
    {
        int a = findSet(eu[i]);
        int b = findSet(ev[i]);
        if (a != b)                 // different trees, so no cycle
        {
            parentUF[a] = b;        // union
            cout << eu[i] << " - " << ev[i] << "  (weight " << ew[i] << ")\n";
            total += ew[i];
            used++;
        }
    }
    cout << "Total MST cost: " << total << endl;
    if (used < N - 1)
        cout << "Graph is disconnected, so this is a spanning forest.\n";
}