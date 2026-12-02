#include <iostream>
#include <string>
using namespace std;

// ---------- Student record ----------
struct Student {
    string rollNo;   // key, e.g. "25K-0039"
    string name;
};

// ---------- Chain node ----------
struct Node {
    Student data;
    Node* next;
    Node(const string& roll, const string& nm) : data{roll, nm}, next(nullptr) {}
};

// ---------- Hash table with separate chaining ----------
class HashTable {
private:
    Node** table;
    int capacity;
    int count;

    // Polynomial rolling hash on the roll number
    int hashFunc(const string& key) const {
        unsigned long h = 0;
        for (char c : key)
            h = h * 31 + c;
        return h % capacity;
    }

    // Rehash into a bigger table when load factor exceeds 0.75
    void rehash() {
        int oldCap = capacity;
        Node** oldTable = table;

        capacity = capacity * 2 + 1;
        table = new Node*[capacity];
        for (int i = 0; i < capacity; i++) table[i] = nullptr;

        for (int i = 0; i < oldCap; i++) {
            Node* cur = oldTable[i];
            while (cur) {
                Node* nxt = cur->next;
                int idx = hashFunc(cur->data.rollNo);
                cur->next = table[idx];
                table[idx] = cur;
                cur = nxt;
            }
        }
        delete[] oldTable;
    }

public:
    HashTable(int cap = 11) : capacity(cap), count(0) {
        table = new Node*[capacity];
        for (int i = 0; i < capacity; i++) table[i] = nullptr;
    }

    ~HashTable() {
        clear();
        delete[] table;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    double loadFactor() const { return (double)count / capacity; }

    // Insert a new student. Returns false if roll number already exists.
    bool insert(const string& rollNo, const string& name) {
        if (search(rollNo)) return false;
        if (loadFactor() > 0.75) rehash();

        int idx = hashFunc(rollNo);
        Node* n = new Node(rollNo, name);
        n->next = table[idx];       // insert at head of chain
        table[idx] = n;
        count++;
        return true;
    }

    // Search by roll number. Returns pointer to student or nullptr.
    Student* search(const string& rollNo) const {
        Node* cur = table[hashFunc(rollNo)];
        while (cur) {
            if (cur->data.rollNo == rollNo) return &cur->data;
            cur = cur->next;
        }
        return nullptr;
    }

    // Update the name of an existing student.
    bool update(const string& rollNo, const string& newName) {
        Student* s = search(rollNo);
        if (!s) return false;
        s->name = newName;
        return true;
    }

    // Remove a student by roll number.
    bool remove(const string& rollNo) {
        int idx = hashFunc(rollNo);
        Node* cur = table[idx];
        Node* prev = nullptr;
        while (cur) {
            if (cur->data.rollNo == rollNo) {
                if (prev) prev->next = cur->next;
                else table[idx] = cur->next;
                delete cur;
                count--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    // Delete all entries.
    void clear() {
        for (int i = 0; i < capacity; i++) {
            Node* cur = table[i];
            while (cur) {
                Node* nxt = cur->next;
                delete cur;
                cur = nxt;
            }
            table[i] = nullptr;
        }
        count = 0;
    }

    // Print the whole table, bucket by bucket.
    void display() const {
        for (int i = 0; i < capacity; i++) {
            cout << "[" << i << "]";
            Node* cur = table[i];
            while (cur) {
                cout << " -> (" << cur->data.rollNo << ", " << cur->data.name << ")";
                cur = cur->next;
            }
            cout << " -> NULL\n";
        }
    }
};

// ---------- Menu driver ----------
int main() {
    HashTable ht;
    int choice;
    string roll, name;

    do {
        cout << "\n1. Insert\n2. Search\n3. Update\n4. Delete\n5. Display\n"
                "6. Size\n7. Clear\n0. Exit\nChoice: ";
        cin >> choice;
        cin.ignore();

        switch (choice) {
        case 1:
            cout << "Roll no: "; getline(cin, roll);
            cout << "Name: ";    getline(cin, name);
            cout << (ht.insert(roll, name) ? "Inserted.\n" : "Roll number already exists.\n");
            break;
        case 2: {
            cout << "Roll no: "; getline(cin, roll);
            Student* s = ht.search(roll);
            if (s) cout << "Found: " << s->rollNo << " - " << s->name << "\n";
            else   cout << "Not found.\n";
            break;
        }
        case 3:
            cout << "Roll no: ";  getline(cin, roll);
            cout << "New name: "; getline(cin, name);
            cout << (ht.update(roll, name) ? "Updated.\n" : "Not found.\n");
            break;
        case 4:
            cout << "Roll no: "; getline(cin, roll);
            cout << (ht.remove(roll) ? "Deleted.\n" : "Not found.\n");
            break;
        case 5:
            ht.display();
            break;
        case 6:
            cout << "Students: " << ht.size()
                 << ", load factor: " << ht.loadFactor() << "\n";
            break;
        case 7:
            ht.clear();
            cout << "Table cleared.\n";
            break;
        case 0:
            cout << "Bye.\n";
            break;
        default:
            cout << "Invalid choice.\n";
        }
    } while (choice != 0);

    return 0;
}