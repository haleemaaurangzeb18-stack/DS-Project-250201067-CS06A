// Generates the same synthetic parcel dataset used by the three programs.
// Usage: generate_dataset [number_of_parcels] [output_csv]
// Default: 50000 parcels written to parcels.csv
#include <iostream>
#include <fstream>
#include <cstdlib>
using namespace std;

int main(int argc, char* argv[]) {
    int n = (argc > 1) ? atoi(argv[1]) : 50000;
    const char* filename = (argc > 2) ? argv[2] : "parcels.csv";
    ofstream out(filename);
    if (!out) {
        cout << "Could not create " << filename << endl;
        return 1;
    }
    out << "id,x,y,weight,priority,zone\n";
    srand(42);
    for (int i = 0; i < n; i++) {
        int id = 100001 + i;
        double x = (rand() % 100000) / 1000.0;
        double y = (rand() % 100000) / 1000.0;
        double weight = (rand() % 199 + 1) / 10.0;
        int priority = rand() % 3 + 1;
        int zone = rand() % 20 + 1;
        out << id << "," << x << "," << y << "," << weight << ","
            << priority << "," << zone << "\n";
    }
    cout << "Wrote " << n << " parcels to " << filename << endl;
    return 0;
}
