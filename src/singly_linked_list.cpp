// Smart Courier Route Optimization System
// Implementation 1: Singly Linked List
//
// The courier starts at (0,0). The system finds the nearest pending
// parcel, delivers it, and then repeats the same process.
//
// Insert at tail: O(1)    Search/Delete/Nearest: O(n)    Space: O(n)

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
using namespace std;

struct Parcel {
    int id;
    double x, y;       // Location in km
    double weight;
    int priority;      // 1 = urgent, 2 = normal, 3 = low
    int zone;
};

struct Node {
    Parcel data;
    Node* next;
    bool selected;     // Used only while showing a route preview
};

void printParcel(Parcel p) {
    cout << "ID: " << p.id
         << " | Zone: " << p.zone
         << " | Location: (" << p.x << ", " << p.y << ")"
         << " | Weight: " << p.weight << " kg"
         << " | Priority: " << p.priority << endl;
}

double currentTimeMs() {
    return clock() * 1000.0 / CLOCKS_PER_SEC;
}

class CourierList {
private:
    Node* head;
    Node* tail;
    int count;

    // Finds nearest node. prev is also returned because in a singly
    // linked list we need the previous node to delete a node.
    Node* findNearestNode(double x, double y, Node* &prev,
                          double &bestDistance, bool ignoreSelected) {
        Node* best = NULL;
        Node* bestPrev = NULL;
        Node* temp = head;
        prev = NULL;
        bestDistance = 1e18;

        while (temp != NULL) {
            if (!ignoreSelected || !temp->selected) {
                double dx = temp->data.x - x;
                double dy = temp->data.y - y;
                double distance = sqrt(dx * dx + dy * dy);

                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = temp;
                    bestPrev = prev;
                }
            }
            prev = temp;
            temp = temp->next;
        }

        prev = bestPrev;
        return best;
    }

public:
    double currentX, currentY;
    double totalDistance;
    int delivered;

    CourierList() {
        head = tail = NULL;
        count = 0;
        currentX = currentY = 0;
        totalDistance = 0;
        delivered = 0;
    }

    ~CourierList() {
        clearList();
    }

    int getCount() {
        return count;
    }

    void clearList() {
        while (head != NULL) {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
        tail = NULL;
        count = 0;
        currentX = currentY = 0;
        totalDistance = 0;
        delivered = 0;
    }

    // Insert at the end. Tail pointer makes this O(1).
    void insertParcel(Parcel p) {
        Node* newNode = new Node;
        newNode->data = p;
        newNode->next = NULL;
        newNode->selected = false;

        if (head == NULL) {
            head = tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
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
                    >> p.weight >> comma >> p.priority >> comma >> p.zone) {
            insertParcel(p);
        }
        return true;
    }

    bool searchParcel(int id, Parcel &result) {
        Node* temp = head;
        while (temp != NULL) {
            if (temp->data.id == id) {
                result = temp->data;
                return true;
            }
            temp = temp->next;
        }
        return false;
    }

    bool deleteParcel(int id) {
        Node* temp = head;
        Node* prev = NULL;

        while (temp != NULL && temp->data.id != id) {
            prev = temp;
            temp = temp->next;
        }
        if (temp == NULL) return false;

        if (prev == NULL) head = temp->next;
        else prev->next = temp->next;

        if (temp == tail) tail = prev;
        delete temp;
        count--;
        return true;
    }

    bool nearestParcel(double x, double y, Parcel &result, double &distance) {
        Node* prev;
        Node* best = findNearestNode(x, y, prev, distance, false);
        if (best == NULL) return false;
        result = best->data;
        return true;
    }

    // Deliver nearest parcel and move courier to that location.
    bool deliverNearest(Parcel &result, double &distance) {
        Node* prev;
        Node* best = findNearestNode(currentX, currentY, prev, distance, false);
        if (best == NULL) return false;

        result = best->data;
        currentX = result.x;
        currentY = result.y;
        totalDistance += distance;
        delivered++;

        if (prev == NULL) head = best->next;
        else prev->next = best->next;

        if (best == tail) tail = prev;
        delete best;
        count--;
        return true;
    }

    // Show next K stops without actually delivering them.
    void showRoute(int stops) {
        if (head == NULL) {
            cout << "No pending parcels." << endl;
            return;
        }
        if (stops > count) stops = count;

        double x = currentX, y = currentY, routeDistance = 0;

        for (int i = 1; i <= stops; i++) {
            Node* prev;
            double distance;
            Node* best = findNearestNode(x, y, prev, distance, true);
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

        // Remove temporary marks.
        Node* temp = head;
        while (temp != NULL) {
            temp->selected = false;
            temp = temp->next;
        }
    }

    void display() {
        cout << "Pending: " << count
             << " | Delivered: " << delivered
             << " | Courier: (" << currentX << ", " << currentY << ")"
             << " | Travelled: " << totalDistance << " km" << endl;

        Node* temp = head;
        int shown = 0;
        while (temp != NULL && shown < 20) {
            printParcel(temp->data);
            temp = temp->next;
            shown++;
        }
        if (count > 20) cout << "... and " << count - 20 << " more parcels." << endl;
    }

    double memoryMB() {
        return count * sizeof(Node) / (1024.0 * 1024.0);
    }
};

// Benchmark for N = 10k, 25k, 50k, 100k.
// Mixed operations = 4000 search + 1000 nearest + 2500 insert + 2500 delete.
void runBenchmark() {
    int sizes[4] = {10000, 25000, 50000, 100000};
    ofstream csv("singly_linked_list_benchmark.csv");
    csv << "data_structure,N,build_ms,search_ms,nearest_ms,insert_ms,"
        << "delete_ms,mixed_ms,estimated_memory_mb\n";

    cout << "\nN\tBuild\tSearch\tNearest\tInsert\tDelete\tMixed\tMemory(MB)" << endl;

    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        CourierList list;
        Parcel p;
        double distance, start;
        double checkTotal = 0;  // Stops compiler from skipping benchmark work

        start = currentTimeMs();
        list.generateData(n);
        double buildTime = currentTimeMs() - start;
        double memory = list.memoryMB();

        start = currentTimeMs();
        for (int i = 0; i < 4000; i++) {
            int id = 100001 + (i * 53) % n;
            if (list.searchParcel(id, p)) checkTotal += p.id;
        }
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
        for (int i = 0; i < 2500; i++) {
            int id = 100001 + (i * 37) % n;
            if (list.deleteParcel(id)) checkTotal++;
        }
        double deleteTime = currentTimeMs() - start;

        double mixedTime = searchTime + nearestTime + insertTime + deleteTime;

        cout << n << "\t" << buildTime << "\t" << searchTime << "\t"
             << nearestTime << "\t" << insertTime << "\t" << deleteTime
             << "\t" << mixedTime << "\t" << memory
             << "\t(check " << checkTotal << ")" << endl;

        csv << "Singly Linked List," << n << "," << buildTime << ","
            << searchTime << "," << nearestTime << "," << insertTime << ","
            << deleteTime << "," << mixedTime << "," << memory << "\n";
    }
    cout << "Saved: singly_linked_list_benchmark.csv" << endl;
}

int main() {
    CourierList list;
    int choice;

    cout << "Smart Courier Route Optimization System" << endl;
    cout << "Implementation 1: Singly Linked List" << endl;

    while (true) {
        cout << "\n1. Generate dataset" << endl;
        cout << "2. Load dataset from CSV" << endl;
        cout << "3. Add parcel" << endl;
        cout << "4. Search parcel by ID" << endl;
        cout << "5. Find nearest parcel" << endl;
        cout << "6. Deliver nearest parcel" << endl;
        cout << "7. Show route (next K stops)" << endl;
        cout << "8. Display parcels" << endl;
        cout << "9. Delete/cancel parcel" << endl;
        cout << "10. Set courier location" << endl;
        cout << "11. Run benchmark" << endl;
        cout << "0. Exit" << endl;
        cout << "Enter choice: ";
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
            else
                cout << "File not found." << endl;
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
        else if (choice == 8) {
            list.display();
        }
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
            runBenchmark();
        }
        else {
            cout << "Invalid choice." << endl;
        }
    }
    return 0;
}
