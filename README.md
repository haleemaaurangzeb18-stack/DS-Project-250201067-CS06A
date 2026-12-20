# Smart Courier Route Optimization System

**Course:** 209111 – Data Structures  
**Instructor:** Hashim Ayub  
**Student:** Haleema Aurangzeb (250201067), Section CS06A  
**Semester:** Fall 2026

## Problem statement

A courier starts at a depot/current location with a large set of pending parcels.
At each step, the system finds the nearest pending parcel, recommends it as the
next delivery stop, marks it delivered, and repeats. This is a greedy
nearest-neighbour heuristic for a travelling-salesman-style courier problem.
The same problem is solved with three separate from-scratch C++ data structures
and benchmarked on identical datasets of 10,000, 25,000, 50,000, and 100,000
parcels.

## Data structures compared

1. **Singly Linked List** — `src/singly_linked_list.cpp`
2. **Doubly Linked List + Stack** — `src/doubly_linked_list_stack.cpp`
   (stack provides delivery history and undo; list supports reverse display)
3. **Graph (Adjacency List) + Priority Queue** — `src/graph_priority_queue.cpp`
   (parcels are vertices, nearby parcels are connected by weighted road edges,
   and Dijkstra's algorithm with a custom min-heap finds the nearest parcel)

## Build and run

With g++ available:

```bash
g++ src/singly_linked_list.cpp -o singly_linked_list
./singly_linked_list

g++ src/doubly_linked_list_stack.cpp -o doubly_linked_list_stack
./doubly_linked_list_stack

g++ src/graph_priority_queue.cpp -o graph_priority_queue
./graph_priority_queue
```

Each program is menu-driven: generate/load a dataset, add/search/delete parcels,
find and deliver the nearest parcel, preview the next K route stops, and run
the automated benchmark (10,000 mixed operations) which exports a CSV log.

## Dataset

Parcels have `id,x,y,weight,priority,zone`. The built-in generator uses
`srand(42)` so all three implementations receive identical records.
`data_scripts/generate_dataset.cpp` can also write the dataset to CSV, and
`data_scripts/sample_parcels.csv` shows the format.

## Benchmark summary (10,000 mixed operations)

| N | Singly (ms) | Doubly + Stack (ms) | Graph + PQ (ms) |
|---:|---:|---:|---:|
| 10,000 | 151 | 158 | 28 |
| 25,000 | 432 | 434 | 38 |
| 50,000 | 1,038 | 1,519 | 103 |
| 100,000 | 4,661 | 6,841 | 219 |

**Verdict:** Graph + Priority Queue is fastest for large-scale mixed operations
and route finding, but uses the most memory and has the slowest build time.
Singly Linked List is simplest and most memory-efficient but slowest for
search/nearest operations at scale. Doubly Linked List + Stack adds undo,
history, and reverse traversal without improving search/nearest complexity.
Full results, plots, and analysis are in `report/` and `benchmarks/`.

## Repository structure

- `src/` — the three C++ implementations
- `data_scripts/` — dataset generator and sample input
- `benchmarks/` — benchmark CSV logs and plots
- `report/` — technical report PDF
