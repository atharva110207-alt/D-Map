#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define MAX_HOMES 20

// Structure representing each resident home on the map
typedef struct {
    int id;             // Unique Home ID (1, 2, 3...)
    int x;              // Map column coordinate
    int y;              // Map row coordinate
    double distance;    // Euclidean distance from MY HOME (Priority Key)
    int served;         // 0 = Unserved, 1 = Served
    char serviceIcon;   // 'E' (Electricity), 'F' (Food), 'W' (Water), or ' '
} Home;

// Array-based Min-Heap Priority Queue
typedef struct {
    Home heap[MAX_HOMES];
    int size;
} PriorityQueue;

// Calculate Euclidean distance from Main Home (mainX, mainY)
double calculateDistance(int x1, int y1, int x2, int y2) {
    return sqrt(pow((double)(x2 - x1), 2) + pow((double)(y2 - y1), 2));
}

// Initialize empty Priority Queue
void initPQ(PriorityQueue *pq) {
    pq->size = 0;
}

// Swap two Home nodes in the heap
void swapHomes(Home *a, Home *b) {
    Home temp = *a;
    *a = *b;
    *b = temp;
}

// Restore Min-Heap property upward after insertion or distance decrease
void heapifyUp(PriorityQueue *pq, int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (pq->heap[index].distance < pq->heap[parent].distance) {
            swapHomes(&pq->heap[index], &pq->heap[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

// Restore Min-Heap property downward after extractMin or distance increase
void heapifyDown(PriorityQueue *pq, int index) {
    int smallest = index;
    int left = 2 * index + 1;
    int right = 2 * index + 2;

    if (left < pq->size && pq->heap[left].distance < pq->heap[smallest].distance) {
        smallest = left;
    }
    if (right < pq->size && pq->heap[right].distance < pq->heap[smallest].distance) {
        smallest = right;
    }

    if (smallest != index) {
        swapHomes(&pq->heap[index], &pq->heap[smallest]);
        heapifyDown(pq, smallest);
    }
}

// CREATE (Enqueue): Insert a new Home into the Min-Heap
int insertPQ(PriorityQueue *pq, Home newHome) {
    if (pq->size >= MAX_HOMES) {
        printf("\n[ERROR] Neighborhood capacity full (Max %d homes)!\n", MAX_HOMES);
        return 0;
    }
    pq->heap[pq->size] = newHome;
    heapifyUp(pq, pq->size);
    pq->size++;
    return 1;
}

// PEEK: View the nearest unserved home without removing it
Home peekMin(PriorityQueue *pq) {
    return pq->heap[0];
}

// EXTRACT-MIN (Dequeue): Remove and return the nearest Home
Home extractMin(PriorityQueue *pq) {
    Home minHome = pq->heap[0];
    pq->heap[0] = pq->heap[pq->size - 1];
    pq->size--;
    heapifyDown(pq, 0);
    return minHome;
}

// Find array index of a Home by its ID inside the heap
int findIndexById(PriorityQueue *pq, int id) {
    for (int i = 0; i < pq->size; i++) {
        if (pq->heap[i].id == id) {
            return i;
        }
    }
    return -1;
}

// UPDATE: Change coordinates of an existing Home and re-heapify
int updateHomeLocation(PriorityQueue *pq, int id, int newX, int newY, int mainX, int mainY) {
    int idx = findIndexById(pq, id);
    if (idx == -1) return 0;

    double oldDist = pq->heap[idx].distance;
    pq->heap[idx].x = newX;
    pq->heap[idx].y = newY;
    pq->heap[idx].distance = calculateDistance(mainX, mainY, newX, newY);

    if (pq->heap[idx].distance < oldDist) {
        heapifyUp(pq, idx);
    } else {
        heapifyDown(pq, idx);
    }
    return 1;
}

// DELETE: Remove a specific Home by ID and restore heap order
int deleteHomeById(PriorityQueue *pq, int id) {
    int idx = findIndexById(pq, id);
    if (idx == -1) return 0;

    pq->heap[idx] = pq->heap[pq->size - 1];
    pq->size--;

    if (idx < pq->size) {
        heapifyUp(pq, idx);
        heapifyDown(pq, idx);
    }
    return 1;
}

// READ: Display current Min-Heap array state
void displayHeapTable(PriorityQueue *pq) {
    if (pq->size == 0) {
        printf("\n[INFO] Priority Queue is currently empty.\n");
        return;
    }
    printf("\n+-------+-----------+----------+---------------+------------------+\n");
    printf("| Heap# | Home ID   | Coords   | Distance (km) | Priority Status  |\n");
    printf("+-------+-----------+----------+---------------+------------------+\n");
    for (int i = 0; i < pq->size; i++) {
        printf("|  [%2d] |  Home #%-2d | (%2d, %2d) |    %6.2f     | %-16s |\n",
               i,
               pq->heap[i].id,
               pq->heap[i].x,
               pq->heap[i].y,
               pq->heap[i].distance,
               (i == 0) ? "NEAREST (ROOT)" : "Queued");
    }
    printf("+-------+-----------+----------+---------------+------------------+\n");
}

#endif