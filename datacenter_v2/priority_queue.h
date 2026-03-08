#pragma once
#include "models.h"
#include <vector>
#include <algorithm>
#include <iostream>

// ============================================================
//  AI COMPONENT 1 — PRIORITY QUEUE
//
//  Before any task is scheduled, all pending tasks are sorted
//  by priority (HIGH first, LOW last).
//  This ensures urgent tasks always get scheduled before
//  less important ones — just like a hospital triage system.
//
//  Uses MAX-HEAP logic: lower priority number = higher urgency
// ============================================================

class PriorityQueue {
public:
    std::vector<Task> heap;

    void push(const Task& t) {
        heap.push_back(t);
        bubble_up(heap.size() - 1);
    }

    Task pop() {
        Task top = heap[0];
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty()) bubble_down(0);
        return top;
    }

    bool empty() const { return heap.empty(); }
    int  size()  const { return heap.size(); }

    void print(bool verbose = true) {
        if (!verbose || heap.empty()) return;
        std::cout << "\n  [PRIORITY QUEUE] " << heap.size() << " task(s) waiting:\n";
        // Print sorted copy
        std::vector<Task> sorted = heap;
        std::sort(sorted.begin(), sorted.end(),
            [](const Task& a, const Task& b){ return a.priority < b.priority; });
        for (const auto& t : sorted) {
            std::cout << "    Task #" << t.id
                      << "  " << t.priority_label()
                      << "  CPU:" << (int)t.cpu_required << "%"
                      << "  RAM:" << (int)t.ram_required << "GB\n";
        }
        std::cout << "  [PRIORITY QUEUE] Highest priority task goes first.\n";
    }

private:
    // Higher priority (lower number) = higher in heap
    void bubble_up(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (heap[parent].priority > heap[i].priority) {
                std::swap(heap[parent], heap[i]);
                i = parent;
            } else break;
        }
    }

    void bubble_down(int i) {
        int n = heap.size();
        while (true) {
            int best = i, l = 2*i+1, r = 2*i+2;
            if (l < n && heap[l].priority < heap[best].priority) best = l;
            if (r < n && heap[r].priority < heap[best].priority) best = r;
            if (best == i) break;
            std::swap(heap[i], heap[best]);
            i = best;
        }
    }
};
