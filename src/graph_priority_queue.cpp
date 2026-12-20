// Smart Courier Route Optimization System
// Implementation 3: Graph (Adjacency List) + Priority Queue
// Each parcel is a vertex; edges connect it to its 6 nearest neighbours.
// Dijkstra with a custom min-heap finds the nearest pending parcel.
#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
using namespace std;
const int MAXV = 200000;      // Maximum vertices (parcels)
struct Parcel {
    int id, priority, zone;   // Priority: 1 urgent, 2 normal, 3 low
    double x, y, weight;      // Location in km, weight in kg
};
struct Edge { int to; double weight; Edge* next; }; // Road to a vertex
void printParcel(Parcel p) {
    cout << "ID: " << p.id << " | Zone: " << p.zone << " | Location: ("
         << p.x << ", " << p.y << ") | Weight: " << p.weight
         << " kg | Priority: " << p.priority << endl;
}
double currentTimeMs() { return clock() * 1000.0 / CLOCKS_PER_SEC; }
// Min-heap priority queue: smallest distance is always on top.
struct HeapItem { int vertex; double distance; };
class PriorityQueue {
private:
    HeapItem* heap; int size;
    void swapItems(int a, int b) {
        HeapItem temp = heap[a]; heap[a] = heap[b]; heap[b] = temp;
    }
public:
    PriorityQueue() { heap = new HeapItem[MAXV]; size = 0; }
    ~PriorityQueue() { delete[] heap; }
    bool isEmpty() { return size == 0; }
    void push(int vertex, double distance) {
        int i = size++;
        heap[i].vertex = vertex; heap[i].distance = distance;
        while (i > 0) {                    // Bubble up
            int parent = (i - 1) / 2;
            if (heap[parent].distance <= heap[i].distance) break;
            swapItems(parent, i); i = parent;
        }
    }
    HeapItem pop() {
        HeapItem top = heap[0];
        heap[0] = heap[--size];
        int i = 0;
        while (true) {                     // Bubble down
            int left = 2*i+1, right = 2*i+2, smallest = i;
            if (left < size && heap[left].distance < heap[smallest].distance)
                smallest = left;
            if (right < size && heap[right].distance < heap[smallest].distance)
                smallest = right;
            if (smallest == i) break;
            swapItems(i, smallest); i = smallest;
        }
        return top;
    }
};
class CourierGraph {
private:
    Parcel* parcels; bool *active, *selected;
    Edge** adj;                 // Adjacency list for every vertex
    int *nextInCell, *parent; double* dist;
    int count, pending, edgeCount, currentVertex, lastTarget;
    int cellHead[100][100];     // 1 km x 1 km grid boxes over the city
    int cell(double value) {
        int c = (int)value;
        return c < 0 ? 0 : (c > 99 ? 99 : c);
    }
    double squaredDistance(double x1, double y1, double x2, double y2) {
        double dx = x2 - x1, dy = y2 - y1;
        return dx*dx + dy*dy;
    }
    int addVertexOnly(Parcel p) {
        int index = count++;
        parcels[index] = p; active[index] = true;
        selected[index] = false; adj[index] = NULL; pending++;
        return index;
    }
    void addToGrid(int index) {
        int cx = cell(parcels[index].x), cy = cell(parcels[index].y);
        nextInCell[index] = cellHead[cx][cy];
        cellHead[cx][cy] = index;
    }
    void addEdgeOneWay(int from, int to, double weight) {
        for (Edge* e = adj[from]; e != NULL; e = e->next)
            if (e->to == to) return;       // Edge already exists
        Edge* edge = new Edge;
        edge->to = to; edge->weight = weight; edge->next = adj[from];
        adj[from] = edge; edgeCount++;
    }
    void addRoad(int a, int b) {
        double weight = sqrt(squaredDistance(parcels[a].x, parcels[a].y,
                                             parcels[b].x, parcels[b].y));
        addEdgeOneWay(a, b, weight); addEdgeOneWay(b, a, weight);
    }
    // Keep the 6 nearest candidates found so far.
    void consider(int index, double squaredDist, int bestIndex[],
                  double bestDist[], int &found) {
        for (int i = 0; i < found; i++) if (bestIndex[i] == index) return;
        int pos = found;
        if (found < 6) found++;
        else if (squaredDist < bestDist[5]) pos = 5;
        else return;
        while (pos > 0 && bestDist[pos-1] > squaredDist) {
            bestDist[pos] = bestDist[pos-1];
            bestIndex[pos] = bestIndex[pos-1]; pos--;
        }
        bestDist[pos] = squaredDist; bestIndex[pos] = index;
    }
    int findSixNearest(double x, double y, int self,
                       int bestIndex[], double bestDist[]) {
        int found = 0;
        if (count <= 2000) {               // Small data: check everyone
            for (int i = 0; i < count; i++) if (i != self)
                consider(i, squaredDistance(x, y, parcels[i].x, parcels[i].y),
                         bestIndex, bestDist, found);
            return found;
        }
        int cx = cell(x), cy = cell(y);
        for (int radius = 1; radius <= 10 && found < 6; radius++)
            for (int gx = cx-radius; gx <= cx+radius; gx++) {
                if (gx < 0 || gx > 99) continue;
                for (int gy = cy-radius; gy <= cy+radius; gy++) {
                    if (gy < 0 || gy > 99) continue;
                    for (int i = cellHead[gx][gy]; i != -1; i = nextInCell[i])
                        if (i != self)
                            consider(i, squaredDistance(x, y, parcels[i].x,
                                                        parcels[i].y),
                                     bestIndex, bestDist, found);
                }
            }
        return found;
    }
    void connectVertex(int index) {
        int bestIndex[6]; double bestDist[6];
        int found = findSixNearest(parcels[index].x, parcels[index].y,
                                   index, bestIndex, bestDist);
        for (int i = 0; i < found; i++) addRoad(index, bestIndex[i]);
    }
    void buildGraph() {
        for (int i = 0; i < 100; i++)
            for (int j = 0; j < 100; j++) cellHead[i][j] = -1;
        for (int i = 0; i < count; i++) addToGrid(i);
        for (int i = 0; i < count; i++) connectVertex(i);
    }
    int indexById(int id) {
        int index = id - 100001;           // Generated IDs map to index
        if (index >= 0 && index < count && parcels[index].id == id)
            return active[index] ? index : -1;
        for (int i = 0; i < count; i++)
            if (active[i] && parcels[i].id == id) return i;
        return -1;
    }
    // Vertex closest to a point: courier's entry point into the graph.
    int nearestVertex(double x, double y) {
        int best = -1; double bestDist = 1e18;
        if (count <= 2000) {
            for (int i = 0; i < count; i++) {
                double d = squaredDistance(x, y, parcels[i].x, parcels[i].y);
                if (d < bestDist) { bestDist = d; best = i; }
            }
            return best;
        }
        int cx = cell(x), cy = cell(y);
        for (int radius = 0; radius <= 100; radius++) {
            for (int gx = cx-radius; gx <= cx+radius; gx++) {
                if (gx < 0 || gx > 99) continue;
                for (int gy = cy-radius; gy <= cy+radius; gy++) {
                    if (gy < 0 || gy > 99) continue;
                    for (int i = cellHead[gx][gy]; i != -1; i = nextInCell[i]) {
                        double d = squaredDistance(x, y, parcels[i].x,
                                                   parcels[i].y);
                        if (d < bestDist) { bestDist = d; best = i; }
                    }
                }
            }
            if (best != -1 && bestDist <= radius*radius) break;
        }
        return best;
    }
    // Dijkstra from source. Stops when the first pending parcel is
    // removed from the priority queue: that parcel is the nearest.
    int dijkstraNearest(int source, bool allowSource, bool ignoreSelected,
                        double &distance) {
        lastTarget = -1;
        if (source < 0) return -1;
        if (allowSource && active[source] &&
            !(ignoreSelected && selected[source])) {
            distance = 0; parent[source] = -1; lastTarget = source;
            return source;
        }
        for (int i = 0; i < count; i++) { dist[i] = 1e18; parent[i] = -1; }
        PriorityQueue pq;
        dist[source] = 0; pq.push(source, 0);
        while (!pq.isEmpty()) {
            HeapItem item = pq.pop();
            int u = item.vertex;
            if (item.distance > dist[u]) continue;
            if (u != source && active[u] && !(ignoreSelected && selected[u])) {
                distance = dist[u]; lastTarget = u; return u;
            }
            for (Edge* e = adj[u]; e != NULL; e = e->next) {
                int v = e->to;
                if (ignoreSelected && selected[v]) continue;
                double newDist = dist[u] + e->weight;
                if (newDist < dist[v]) {
                    dist[v] = newDist; parent[v] = u; pq.push(v, newDist);
                }
            }
        }
        return -1;
    }
    int nearestFromPoint(double x, double y, bool ignoreSelected,
                         double &distance) {
        int entry = nearestVertex(x, y);
        if (entry == -1) return -1;
        double entryDistance = sqrt(squaredDistance(x, y, parcels[entry].x,
                                                    parcels[entry].y));
        int target = dijkstraNearest(entry, true, ignoreSelected, distance);
        if (target != -1) distance += entryDistance;
        return target;
    }
public:
    double currentX, currentY, totalDistance;
    int delivered;
    CourierGraph() {
        parcels = new Parcel[MAXV]; active = new bool[MAXV];
        selected = new bool[MAXV]; adj = new Edge*[MAXV];
        nextInCell = new int[MAXV]; parent = new int[MAXV]; dist = new double[MAXV];
        count = pending = edgeCount = delivered = 0;
        currentVertex = lastTarget = -1;
        currentX = currentY = totalDistance = 0;
        for (int i = 0; i < 100; i++)
            for (int j = 0; j < 100; j++) cellHead[i][j] = -1;
    }
    ~CourierGraph() {
        clearGraph();
        delete[] parcels; delete[] active; delete[] selected;
        delete[] adj; delete[] nextInCell; delete[] parent; delete[] dist;
    }
    int getCount() { return pending; }
    int getEdgeCount() { return edgeCount; }
    void clearGraph() {
        for (int i = 0; i < count; i++) {
            Edge* edge = adj[i];
            while (edge != NULL) {
                Edge* next = edge->next; delete edge; edge = next;
            }
            adj[i] = NULL;
        }
        count = pending = edgeCount = delivered = 0;
        currentVertex = lastTarget = -1;
        currentX = currentY = totalDistance = 0;
        for (int i = 0; i < 100; i++)
            for (int j = 0; j < 100; j++) cellHead[i][j] = -1;
    }
    void setCurrentLocation(double x, double y) {
        currentX = x; currentY = y; currentVertex = -1;
    }
    // Insert a new parcel vertex and connect it to nearby vertices.
    void insertParcel(Parcel p) {
        if (count >= MAXV) return;
        int index = addVertexOnly(p);
        addToGrid(index); connectVertex(index);
    }
    // Same seed (42) in all 3 codes = same dataset = fair comparison.
    void generateData(int n) {
        clearGraph();
        if (n > MAXV) n = MAXV;
        srand(42);
        for (int i = 0; i < n; i++) {
            Parcel p;
            p.id = 100001 + i;
            p.x = (rand() % 100000) / 1000.0; p.y = (rand() % 100000) / 1000.0;
            p.weight = (rand() % 199 + 1) / 10.0;
            p.priority = rand() % 3 + 1; p.zone = rand() % 20 + 1;
            addVertexOnly(p);
        }
        buildGraph();
    }
    // CSV format: id,x,y,weight,priority,zone
    bool loadData(string filename) {
        ifstream file(filename.c_str());
        if (!file) return false;
        clearGraph();
        string header; getline(file, header);
        Parcel p; char comma;
        while (count < MAXV &&
               file >> p.id >> comma >> p.x >> comma >> p.y >> comma
                    >> p.weight >> comma >> p.priority >> comma >> p.zone)
            addVertexOnly(p);
        buildGraph();
        return true;
    }
    bool searchParcel(int id, Parcel &result) {
        int index = indexById(id);
        if (index == -1) return false;
        result = parcels[index]; return true;
    }
    // Lazy deletion: mark inactive. Vertex stays for road travel.
    bool deleteParcel(int id) {
        int index = indexById(id);
        if (index == -1) return false;
        active[index] = false; pending--; return true;
    }
    bool nearestParcel(double x, double y, Parcel &result, double &distance) {
        int target = nearestFromPoint(x, y, false, distance);
        if (target == -1) return false;
        result = parcels[target]; return true;
    }
    bool deliverNearest(Parcel &result, double &distance) {
        int target;
        if (currentVertex != -1)
            target = dijkstraNearest(currentVertex, false, false, distance);
        else
            target = nearestFromPoint(currentX, currentY, false, distance);
        if (target == -1) return false;
        result = parcels[target]; active[target] = false; pending--;
        currentVertex = target; currentX = result.x; currentY = result.y;
        totalDistance += distance; delivered++;
        return true;
    }
    void printPath(int vertex) {
        if (parent[vertex] != -1) { printPath(parent[vertex]); cout << " -> "; }
        cout << parcels[vertex].id;
    }
    void printLastPath() {
        if (lastTarget == -1) return;
        cout << "Shortest path: "; printPath(lastTarget); cout << endl;
    } // Path from Dijkstra parent pointers
    // Show next K stops without actually delivering them.
    void showRoute(int stops) {
        if (pending == 0) { cout << "No pending parcels." << endl; return; }
        if (stops > pending) stops = pending;
        int* chosen = new int[stops];
        int chosenCount = 0, source = currentVertex;
        double routeDistance = 0; // Greedy route
        for (int i = 1; i <= stops; i++) {
            double distance = 0; int target;
            if (source != -1)
                target = dijkstraNearest(source, false, true, distance);
            else
                target = nearestFromPoint(currentX, currentY, true, distance);
            if (target == -1) break;
            selected[target] = true; chosen[chosenCount++] = target;
            routeDistance += distance; source = target;
            cout << i << ". Parcel " << parcels[target].id << " | Zone "
                 << parcels[target].zone << " | Distance: " << distance
                 << " km | Total: " << routeDistance << " km" << endl;
        }
        for (int i = 0; i < chosenCount; i++) selected[chosen[i]] = false;
        delete[] chosen;
    }
    void display() {
        cout << "Pending: " << pending << " | Delivered: " << delivered
             << " | Courier: (" << currentX << ", " << currentY << ")"
             << " | Travelled: " << totalDistance << " km" << endl;
        cout << "Graph vertices: " << count << " | Edges: " << edgeCount << endl;
        int shown = 0;
        for (int i = 0; i < count && shown < 20; i++) {
            if (!active[i]) continue;
            printParcel(parcels[i]); shown++;
        }
        if (pending > 20)
            cout << "... and " << pending - 20 << " more parcels." << endl;
    }
    double memoryMB() {
        double bytes = count * (sizeof(Parcel) + sizeof(Edge*) + 40)
                     + edgeCount * sizeof(Edge);
        return bytes / (1024.0 * 1024.0); // Estimated memory
    }
};
// Benchmark N = 10k, 25k, 50k, 100k. Mixed operations per size:
// 4000 search + 1000 nearest + 2500 insert + 2500 delete = 10000.
void runBenchmark() {
    int sizes[4] = {10000, 25000, 50000, 100000};
    ofstream csv("graph_priority_queue_benchmark.csv");
    csv << "data_structure,N,build_ms,search_ms,nearest_ms,insert_ms,"
        << "delete_ms,mixed_ms,estimated_memory_mb\n"; // CSV header
    cout << "\nN\tBuild\tSearch\tNearest\tInsert\tDelete\tMixed\tMemory(MB)" << endl;
    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        CourierGraph graph; Parcel p;
        double distance, start, checkTotal = 0;
        start = currentTimeMs(); graph.generateData(n);
        double buildTime = currentTimeMs() - start;
        double memory = graph.memoryMB();
        start = currentTimeMs();
        for (int i = 0; i < 4000; i++)
            if (graph.searchParcel(100001 + (i*53)%n, p)) checkTotal += p.id;
        double searchTime = currentTimeMs() - start;
        srand(12345); start = currentTimeMs();
        for (int i = 0; i < 1000; i++) {
            double x = (rand() % 100000) / 1000.0;
            double y = (rand() % 100000) / 1000.0;
            if (graph.nearestParcel(x, y, p, distance)) checkTotal += distance;
        }
        double nearestTime = currentTimeMs() - start;
        srand(999); start = currentTimeMs();
        for (int i = 0; i < 2500; i++) {
            p.id = 900000000 + i;
            p.x = (rand() % 100000) / 1000.0; p.y = (rand() % 100000) / 1000.0;
            p.weight = (rand() % 199 + 1) / 10.0;
            p.priority = rand() % 3 + 1; p.zone = rand() % 20 + 1;
            graph.insertParcel(p);
        }
        double insertTime = currentTimeMs() - start;
        start = currentTimeMs();
        for (int i = 0; i < 2500; i++)
            if (graph.deleteParcel(100001 + (i*37)%n)) checkTotal++;
        double deleteTime = currentTimeMs() - start;
        double mixedTime = searchTime + nearestTime + insertTime + deleteTime;
        cout << n << "\t" << buildTime << "\t" << searchTime << "\t"
             << nearestTime << "\t" << insertTime << "\t" << deleteTime
             << "\t" << mixedTime << "\t" << memory << "\t(check "
             << checkTotal << ")" << endl;
        csv << "Graph + Priority Queue," << n << "," << buildTime << ","
            << searchTime << "," << nearestTime << "," << insertTime << ","
            << deleteTime << "," << mixedTime << "," << memory << "\n";
    }
    cout << "Saved: graph_priority_queue_benchmark.csv" << endl;
}
int main() {
    CourierGraph graph; int choice;
    cout << "Smart Courier Route Optimization System" << endl;
    cout << "Implementation 3: Graph (Adjacency List) + Priority Queue" << endl;
    while (true) {
        cout << "\n1. Generate dataset\n2. Load dataset from CSV\n"
             << "3. Add parcel\n4. Search parcel by ID\n5. Find nearest parcel\n"
             << "6. Deliver nearest parcel\n7. Show route (next K stops)\n"
             << "8. Display parcels/graph\n9. Delete/cancel parcel\n"
             << "10. Set courier location\n11. Run benchmark\n0. Exit\nEnter choice: ";
        cin >> choice;
        if (choice == 0) break;
        if (choice == 1) {
            int n; cout << "How many parcels? "; cin >> n; graph.generateData(n);
            cout << "Generated " << graph.getCount() << " parcels, "
                 << graph.getEdgeCount() << " adjacency edges." << endl;
        }
        else if (choice == 2) {
            string filename; cout << "CSV filename: "; cin >> filename;
            if (graph.loadData(filename))
                cout << "Loaded " << graph.getCount() << " parcels." << endl;
            else cout << "File not found." << endl;
        }
        else if (choice == 3) {
            Parcel p, old;
            cout << "ID: "; cin >> p.id; cout << "X: "; cin >> p.x;
            cout << "Y: "; cin >> p.y; cout << "Weight: "; cin >> p.weight;
            cout << "Priority (1-3): "; cin >> p.priority;
            cout << "Zone: "; cin >> p.zone;
            if (graph.searchParcel(p.id, old))
                cout << "This ID already exists." << endl;
            else { graph.insertParcel(p);
                cout << "Parcel added and connected to nearby parcels." << endl; }
        }
        else if (choice == 4) {
            int id; Parcel p;
            cout << "Enter ID: "; cin >> id;
            if (graph.searchParcel(id, p)) printParcel(p);
            else cout << "Parcel not found." << endl;
        }
        else if (choice == 5) {
            Parcel p; double distance;
            if (graph.nearestParcel(graph.currentX, graph.currentY, p, distance)) {
                cout << "Nearest parcel is " << distance << " km away:" << endl;
                printParcel(p); graph.printLastPath();
            } else cout << "No pending parcels." << endl;
        }
        else if (choice == 6) {
            Parcel p; double distance;
            if (graph.deliverNearest(p, distance)) {
                cout << "Delivered parcel " << p.id
                     << " after " << distance << " km." << endl;
                graph.printLastPath();
                cout << "Total travelled: " << graph.totalDistance << " km" << endl;
            } else cout << "No pending parcels." << endl;
        }
        else if (choice == 7) {
            int stops; cout << "How many stops? "; cin >> stops;
            graph.showRoute(stops); // Route preview
        }
        else if (choice == 8) graph.display();
        else if (choice == 9) {
            int id; cout << "Enter ID to delete: "; cin >> id;
            if (graph.deleteParcel(id)) cout << "Parcel deleted." << endl;
            else cout << "Parcel not found." << endl;
        }
        else if (choice == 10) {
            double x, y;
            cout << "Courier X: "; cin >> x; cout << "Courier Y: "; cin >> y;
            graph.setCurrentLocation(x, y); cout << "Location updated." << endl;
        }
        else if (choice == 11) runBenchmark();
        else cout << "Invalid choice." << endl;
    }
    return 0;
}
