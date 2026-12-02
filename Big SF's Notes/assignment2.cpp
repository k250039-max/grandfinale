#include <iostream>
using namespace std;

const int M = 5;
const int N = 3;
const int S = 9;

int allowed[M] = {1, 2, 3, 4, 5};
int code[N];
int total = 0;
int currentSum = 0;

void sortAllowed() {
    for (int i = 1; i < M; i++) {
        int key = allowed[i];
        int j = i - 1;
        while (j >= 0 && allowed[j] > key) {
            allowed[j + 1] = allowed[j];
            j--;
        }
        allowed[j + 1] = key;
    }
}

void printCode() {
    for (int i = 0; i < N; i++) {
        cout << code[i];
        if (i < N - 1) cout << " ";
    }
    cout << endl;
}

void generate(int start, int k) {
    if (k == N) {
        if (currentSum == S) {
            total++;
            printCode();
        }
        return;
    }
    for (int i = start; i < M; i++) {
        if (k > 0 && allowed[i] <= code[k - 1]) continue;
        if (currentSum + allowed[i] > S) break;
        code[k] = allowed[i];
        currentSum += allowed[i];
        generate(i + 1, k + 1);
        currentSum -= allowed[i];
    }
}

int main() {
    sortAllowed();
    cout << "Valid access codes:" << endl;
    generate(0, 0);
    if (total == 0) cout << "No valid access code exists." << endl;
    else cout << endl << "Total valid codes: " << total << endl;
    return 0;
}