#include <iostream>
#include <string>
using namespace std;

// ---------- Student record (struct) ----------
struct Student {
    string rollNo;   // key, e.g. "25K-0039"
    string name;
};

const int EMPTY = 0, OCCUPIED = 1, DELETED = 2;

// ---------- One slot of the table (class) ----------
class Slot {
public:
    Student data;
    int state;
    Slot() : state(EMPTY) {}
};

// ---------- Hash table with linear probing ----------
class HashTable {
private:
    Slot* table;
    int capacity;
    int count;   // OCCUPIED slots
    int used;    // OCCUPIED + DELETED slots (what actually slows probing)

    int hashFunc(const string& key) const {
        unsigned long h = 0;
        for (char c : key)
            h = h * 31 + c;
        return h % capacity;
    }

    // Returns index of the slot holding rollNo, or -1.
    int findIndex(const string& rollNo) const {
        int idx = hashFunc(rollNo);
        for (int i = 0; i < capacity; i++) {
            int pos = (idx + i) % capacity;
            if (table[pos].state == EMPTY) return -1;           // end of probe sequence
            if (table[pos].state == OCCUPIED && table[pos].data.rollNo == rollNo)
                return pos;                                      // DELETED slots are skipped
        }
        return -1;
    }

    // Grow the table and reinsert every OCCUPIED entry (also clears DELETED slots).
    void rehash() {
        int oldCap = capacity;
        Slot* oldTable = table;

        capacity = capacity * 2 + 1;
        table = new Slot[capacity];
        count = 0;
        used = 0;

        for (int i = 0; i < oldCap; i++)
            if (oldTable[i].state == OCCUPIED)
                insert(oldTable[i].data.rollNo, oldTable[i].data.name);

        delete[] oldTable;
    }

public:
    HashTable(int cap = 11) : capacity(cap), count(0), used(0) {
        table = new Slot[capacity];
    }

    ~HashTable() { delete[] table; }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    double loadFactor() const { return (double)count / capacity; }

    // Insert a new student. Returns false if roll number already exists.
    bool insert(const string& rollNo, const string& name) {
        if (findIndex(rollNo) != -1) return false;
        if ((used + 1) > 0.7 * capacity) rehash();

        int idx = hashFunc(rollNo);
        for (int i = 0; i < capacity; i++) {
            int pos = (idx + i) % capacity;
            if (table[pos].state != OCCUPIED) {      // EMPTY or DELETED
                if (table[pos].state == EMPTY) used++;
                table[pos].data.rollNo = rollNo;
                table[pos].data.name = name;
                table[pos].state = OCCUPIED;
                count++;
                return true;
            }
        }
        return false;   // not reachable because of the load limit
    }

    // Search by roll number. Returns pointer to student or nullptr.
    Student* search(const string& rollNo) const {
        int pos = findIndex(rollNo);
        return pos == -1 ? nullptr : &table[pos].data;
    }

    // Update the name of an existing student.
    bool update(const string& rollNo, const string& newName) {
        Student* s = search(rollNo);
        if (!s) return false;
        s->name = newName;
        return true;
    }

    // Remove a student (lazy deletion: mark slot DELETED).
    bool remove(const string& rollNo) {
        int pos = findIndex(rollNo);
        if (pos == -1) return false;
        table[pos].state = DELETED;
        count--;
        return true;
    }

    // Delete all entries.
    void clear() {
        for (int i = 0; i < capacity; i++)
            table[i].state = EMPTY;
        count = 0;
        used = 0;
    }

    // Print every slot.
    void display() const {
        for (int i = 0; i < capacity; i++) {
            cout << "[" << i << "] ";
            if (table[i].state == OCCUPIED)
                cout << table[i].data.rollNo << ", " << table[i].data.name << "\n";
            else if (table[i].state == DELETED)
                cout << "<deleted>\n";
            else
                cout << "<empty>\n";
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