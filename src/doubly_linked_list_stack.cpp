// Smart Courier Route Optimization System
// Implementation 2: Doubly Linked List + Stack
// Pending parcels: doubly linked list (forward + backward movement).
// Delivered parcels: stack, for delivery history and undo (LIFO).
// Insert/push/pop: O(1)    Search/Delete/Nearest: O(n)    Space: O(n)

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
using namespace std;

struct Parcel {
    int id, priority, zone;   // Priority: 1 urgent, 2 normal, 3 low
    double x, y, weight;      // Location in km, weight in kg
};

struct Node {
    Parcel data;
    Node *prev, *next;
    bool selected;            // Used only while showing a route preview
};

void printParcel(Parcel p) {
    cout << "ID: " << p.id << " | Zone: " << p.zone
         << " | Location: (" << p.x << ", " << p.y << ")"
         << " | Weight: " << p.weight << " kg"
         << " | Priority: " << p.priority << endl;
}

double currentTimeMs() { return clock() * 1000.0 / CLOCKS_PER_SEC; }

// Stack for delivery history. Last delivered parcel is on top.
struct StackNode {
    Parcel data;
    double oldX, oldY, distance; // Location/distance before delivery
    StackNode* next;
};

class Stack {
private:
    StackNode* top;
public:
    Stack() { top = NULL; }
    ~Stack() { clearStack(); }

    void clearStack() {
        while (top != NULL) {
            StackNode* temp = top;
            top = top->next;
            delete temp;
        }
    }

    void push(Parcel p, double oldX, double oldY, double distance) {
        StackNode* newNode = new StackNode;
        newNode->data = p;
        newNode->oldX = oldX;
        newNode->oldY = oldY;
        newNode->distance = distance;
        newNode->next = top;
        top = newNode;
    }

    bool pop(Parcel &p, double &oldX, double &oldY, double &distance) {
        if (top == NULL) return false;
        StackNode* temp = top;
        p = temp->data;
        oldX = temp->oldX;
        oldY = temp->oldY;
        distance = temp->distance;
        top = top->next;
        delete temp;
        return true;
    }

    void display() {
        if (top == NULL) {
            cout << "No deliveries yet." << endl;
            return;
        }
        cout << "Delivery history (latest first):" << endl;
        for (StackNode* temp = top; temp != NULL; temp = temp->next)
            printParcel(temp->data);
    }
};

class CourierList {
private:
    Node *head, *tail;
    int count;
    Stack history;

    Node* findNearestNode(double x, double y, double &bestDistance,
                          bool ignoreSelected) {
        Node* best = NULL;
        bestDistance = 1e18;
        for (Node* temp = head; temp != NULL; temp = temp->next) {
            if (!ignoreSelected || !temp->selected) {
                double dx = temp->data.x - x;
                double dy = temp->data.y - y;
                double distance = sqrt(dx * dx + dy * dy);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = temp;
                }
            }
        }
        return best;
    }

    // Remove a node using its prev and next pointers.
    void removeNode(Node* node) {
        if (node->prev == NULL) head = node->next;
        else node->prev->next = node->next;

        if (node->next == NULL) tail = node->prev;
        else node->next->prev = node->prev;

        delete node;
        count--;
    }

public:
    double currentX, currentY, totalDistance;
    int delivered;

    CourierList() {
        head = tail = NULL;
        count = delivered = 0;
        currentX = currentY = totalDistance = 0;
    }
    ~CourierList() { clearList(); }
    int getCount() { return count; }

    void clearList() {
        while (head != NULL) {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
        tail = NULL;
        count = delivered = 0;
        currentX = currentY = totalDistance = 0;
        history.clearStack();
    }

    // Insert at the end. Tail pointer makes this O(1).
    void insertParcel(Parcel p) {
        Node* newNode = new Node;
        newNode->data = p;
        newNode->prev = tail;
        newNode->next = NULL;
        newNode->selected = false;
        if (head == NULL) head = newNode;
        else tail->next = newNode;
        tail = newNode;
        count++;
    }

    // Same seed (42) in all 3 codes = same dataset = fair comparison.
    void generateData(int n) {
        clearList();
        srand(42);
        for (int i = 0; i < n; i++) {
            Parcel p;
            p.id = 100001 + i;
            p.x = (rand() % 100000) / 1000.0;
            p.y = (rand() % 100000) / 1000.0;
            p.weight = (rand() % 199 + 1) / 10.0;
            p.priority = rand() % 3 + 1;
            p.zone = rand() % 20 + 1;
            insertParcel(p);
        }
    }

    // CSV format: id,x,y,weight,priority,zone
    bool loadData(string filename) {
        ifstream file(filename.c_str());
        if (!file) return false;
        clearList();
        string header;
        getline(file, header);       // Skip header line
        Parcel p;
        char comma;
        while (file >> p.id >> comma >> p.x >> comma >> p.y >> comma
                    >> p.weight >> comma >> p.priority >> comma >> p.zone)
            insertParcel(p);
        return true;
    }

    bool searchParcel(int id, Parcel &result) {
        for (Node* temp = head; temp != NULL; temp = temp->next) {
            if (temp->data.id == id) {
                result = temp->data;
                return true;
            }
        }
        return false;
    }

    bool deleteParcel(int id) {
        Node* temp = head;
        while (temp != NULL && temp->data.id != id) temp = temp->next;
        if (temp == NULL) return false;
        removeNode(temp);
        return true;
    }

    bool nearestParcel(double x, double y, Parcel &result, double &distance) {
        Node* best = findNearestNode(x, y, distance, false);
        if (best == NULL) return false;
        result = best->data;
        return true;
    }

    // Deliver nearest parcel, move courier, and push it on stack.
    bool deliverNearest(Parcel &result, double &distance) {
        Node* best = findNearestNode(currentX, currentY, distance, false);
        if (best == NULL) return false;
        result = best->data;
        history.push(result, currentX, currentY, distance);
        currentX = result.x;
        currentY = result.y;
        totalDistance += distance;
        delivered++;
        removeNode(best);
        return true;
    }

    // Undo last delivery: pop from stack and put parcel back in list.
    bool undoLastDelivery(Parcel &result) {
        double oldX, oldY, distance;
        if (!history.pop(result, oldX, oldY, distance)) return false;
        insertParcel(result);
        currentX = oldX;
        currentY = oldY;
        totalDistance -= distance;
        delivered--;
        return true;
    }

    void showHistory() { history.display(); }

    // Show next K stops without actually delivering them.
    void showRoute(int stops) {
        if (head == NULL) {
            cout << "No pending parcels." << endl;
            return;
        }
        if (stops > count) stops = count;
        double x = currentX, y = currentY, routeDistance = 0;
        for (int i = 1; i <= stops; i++) {
            double distance;
            Node* best = findNearestNode(x, y, distance, true);
            if (best == NULL) break;
            best->selected = true;
            routeDistance += distance;
            x = best->data.x;
            y = best->data.y;
            cout << i << ". Parcel " << best->data.id
                 << " | Zone " << best->data.zone
                 << " | Distance: " << distance << " km"
                 << " | Total: " << routeDistance << " km" << endl;
        }
        for (Node* temp = head; temp != NULL; temp = temp->next)
            temp->selected = false;
    }

    void display() {
        cout << "Pending: " << count << " | Delivered: " << delivered
             << " | Courier: (" << currentX << ", " << currentY << ")"
             << " | Travelled: " << totalDistance << " km" << endl;
        int shown = 0;
        for (Node* temp = head; temp != NULL && shown < 20; temp = temp->next) {
            printParcel(temp->data);
            shown++;
        }
        if (count > 20) cout << "... and " << count - 20 << " more parcels." << endl;
    }

    // Backward traversal is possible because every node has prev.
    void displayReverse() {
        cout << "Pending parcels in reverse order (first 20):" << endl;
        int shown = 0;
        for (Node* temp = tail; temp != NULL && shown < 20; temp = temp->prev) {
            printParcel(temp->data);
            shown++;
        }
        if (count > 20) cout << "... and " << count - 20 << " more parcels." << endl;
    }

    double memoryMB() { return count * sizeof(Node) / (1024.0 * 1024.0); }
};

// Benchmark N = 10k, 25k, 50k, 100k. Mixed operations per size:
// 4000 search + 1000 nearest + 2500 insert + 2500 delete = 10000.
void runBenchmark() {
    int sizes[4] = {10000, 25000, 50000, 100000};
    ofstream csv("doubly_linked_list_stack_benchmark.csv");
    csv << "data_structure,N,build_ms,search_ms,nearest_ms,insert_ms,"
        << "delete_ms,mixed_ms,estimated_memory_mb\n";
    cout << "\nN\tBuild\tSearch\tNearest\tInsert\tDelete\tMixed\tMemory(MB)" << endl;

    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        CourierList list;
        Parcel p;
        double distance, start, checkTotal = 0;

        start = currentTimeMs();
        list.generateData(n);
        double buildTime = currentTimeMs() - start;
        double memory = list.memoryMB();

        start = currentTimeMs();
        for (int i = 0; i < 4000; i++)
            if (list.searchParcel(100001 + (i * 53) % n, p)) checkTotal += p.id;
        double searchTime = currentTimeMs() - start;

        srand(12345);
        start = currentTimeMs();
        for (int i = 0; i < 1000; i++) {
            double x = (rand() % 100000) / 1000.0;
            double y = (rand() % 100000) / 1000.0;
            if (list.nearestParcel(x, y, p, distance)) checkTotal += distance;
        }
        double nearestTime = currentTimeMs() - start;

        srand(999);
        start = currentTimeMs();
        for (int i = 0; i < 2500; i++) {
            p.id = 900000000 + i;
            p.x = (rand() % 100000) / 1000.0;
            p.y = (rand() % 100000) / 1000.0;
            p.weight = (rand() % 199 + 1) / 10.0;
            p.priority = rand() % 3 + 1;
            p.zone = rand() % 20 + 1;
            list.insertParcel(p);
        }
        double insertTime = currentTimeMs() - start;

        start = currentTimeMs();
        for (int i = 0; i < 2500; i++)
            if (list.deleteParcel(100001 + (i * 37) % n)) checkTotal++;
        double deleteTime = currentTimeMs() - start;
        double mixedTime = searchTime + nearestTime + insertTime + deleteTime;

        cout << n << "\t" << buildTime << "\t" << searchTime << "\t"
             << nearestTime << "\t" << insertTime << "\t" << deleteTime
             << "\t" << mixedTime << "\t" << memory
             << "\t(check " << checkTotal << ")" << endl;
        csv << "Doubly Linked List + Stack," << n << "," << buildTime << ","
            << searchTime << "," << nearestTime << "," << insertTime << ","
            << deleteTime << "," << mixedTime << "," << memory << "\n";
    }
    cout << "Saved: doubly_linked_list_stack_benchmark.csv" << endl;
}

int main() {
    CourierList list;
    int choice;
    cout << "Smart Courier Route Optimization System" << endl;
    cout << "Implementation 2: Doubly Linked List + Stack" << endl;

    while (true) {
        cout << "\n1. Generate dataset\n2. Load dataset from CSV\n"
             << "3. Add parcel\n4. Search parcel by ID\n"
             << "5. Find nearest parcel\n6. Deliver nearest parcel\n"
             << "7. Show route (next K stops)\n8. Display parcels\n"
             << "9. Delete/cancel parcel\n10. Set courier location\n"
             << "11. Undo last delivery (Stack pop)\n"
             << "12. Show delivery history (Stack)\n"
             << "13. Display parcels in reverse\n14. Run benchmark\n"
             << "0. Exit\nEnter choice: ";
        cin >> choice;
        if (choice == 0) break;

        if (choice == 1) {
            int n;
            cout << "How many parcels? ";
            cin >> n;
            list.generateData(n);
            cout << "Generated " << list.getCount() << " parcels." << endl;
        }
        else if (choice == 2) {
            string filename;
            cout << "CSV filename: ";
            cin >> filename;
            if (list.loadData(filename))
                cout << "Loaded " << list.getCount() << " parcels." << endl;
            else cout << "File not found." << endl;
        }
        else if (choice == 3) {
            Parcel p, old;
            cout << "ID: "; cin >> p.id;
            cout << "X: "; cin >> p.x;
            cout << "Y: "; cin >> p.y;
            cout << "Weight: "; cin >> p.weight;
            cout << "Priority (1-3): "; cin >> p.priority;
            cout << "Zone: "; cin >> p.zone;
            if (list.searchParcel(p.id, old))
                cout << "This ID already exists." << endl;
            else {
                list.insertParcel(p);
                cout << "Parcel added." << endl;
            }
        }
        else if (choice == 4) {
            int id;
            Parcel p;
            cout << "Enter ID: ";
            cin >> id;
            if (list.searchParcel(id, p)) printParcel(p);
            else cout << "Parcel not found." << endl;
        }
        else if (choice == 5) {
            Parcel p;
            double distance;
            if (list.nearestParcel(list.currentX, list.currentY, p, distance)) {
                cout << "Nearest parcel is " << distance << " km away:" << endl;
                printParcel(p);
            } else cout << "No pending parcels." << endl;
        }
        else if (choice == 6) {
            Parcel p;
            double distance;
            if (list.deliverNearest(p, distance)) {
                cout << "Delivered parcel " << p.id
                     << " after " << distance << " km." << endl;
                cout << "Total travelled: " << list.totalDistance << " km" << endl;
            } else cout << "No pending parcels." << endl;
        }
        else if (choice == 7) {
            int stops;
            cout << "How many stops? ";
            cin >> stops;
            list.showRoute(stops);
        }
        else if (choice == 8) list.display();
        else if (choice == 9) {
            int id;
            cout << "Enter ID to delete: ";
            cin >> id;
            if (list.deleteParcel(id)) cout << "Parcel deleted." << endl;
            else cout << "Parcel not found." << endl;
        }
        else if (choice == 10) {
            cout << "Courier X: ";
            cin >> list.currentX;
            cout << "Courier Y: ";
            cin >> list.currentY;
            cout << "Location updated." << endl;
        }
        else if (choice == 11) {
            Parcel p;
            if (list.undoLastDelivery(p))
                cout << "Undo done. Parcel " << p.id << " is pending again." << endl;
            else cout << "No delivery to undo." << endl;
        }
        else if (choice == 12) list.showHistory();
        else if (choice == 13) list.displayReverse();
        else if (choice == 14) runBenchmark();
        else cout << "Invalid choice." << endl;
    }
    return 0;
}
