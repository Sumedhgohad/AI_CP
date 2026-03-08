#pragma once
#include "models.h"
#include <vector>
#include <queue>
#include <iostream>
#include <iomanip>

// ============================================================
//  AI COMPONENT 3 — BFS REALLOCATION
//
//  When a server FAILS, its tasks need to be reassigned.
//  BFS explores servers level by level:
//
//  Level 0 = servers with load < 40%  (least loaded — try first)
//  Level 1 = servers with load 40-70% (moderate load)
//  Level 2 = servers with load > 70%  (heavy — last resort)
//
//  BFS guarantees we always try the least loaded servers first
//  before moving to busier ones. This minimizes overload risk
//  during failure recovery.
// ============================================================

class BFSReallocator {
public:

    // Returns server_id to assign task to, or -1 if none found
    int find_server(const Task& task,
                    const std::vector<Server>& servers,
                    bool verbose = true) {

        if (verbose) {
            std::cout << "\n  [BFS] Searching for server to take Task #"
                      << task.id << "\n";
        }

        // Build 3 BFS levels based on load
        std::queue<int> level0, level1, level2;

        for (const auto& s : servers) {
            if (!s.can_handle(task)) continue;
            if      (s.load_score() < 40.0) level0.push(s.id);
            else if (s.load_score() < 70.0) level1.push(s.id);
            else                            level2.push(s.id);
        }

        if (verbose) {
            std::cout << "  [BFS] Level 0 (load <40%) : "
                      << level0.size() << " server(s)\n";
            std::cout << "  [BFS] Level 1 (load <70%) : "
                      << level1.size() << " server(s)\n";
            std::cout << "  [BFS] Level 2 (load >70%) : "
                      << level2.size() << " server(s)\n";
        }

        // Try levels in order — BFS style (shallowest first)
        auto try_level = [&](std::queue<int>& lvl, int level_num) -> int {
            while (!lvl.empty()) {
                int sid = lvl.front(); lvl.pop();
                const Server* s = nullptr;
                for (const auto& sv : servers)
                    if (sv.id == sid) { s = &sv; break; }
                if (s && s->can_handle(task)) {
                    if (verbose)
                        std::cout << "  [BFS] Found SRV-" << sid
                                  << " at Level " << level_num
                                  << "  (Load: " << std::fixed
                                  << std::setprecision(1) << s->load_score() << "%)\n";
                    return sid;
                }
            }
            return -1;
        };

        int result = try_level(level0, 0);
        if (result != -1) return result;

        result = try_level(level1, 1);
        if (result != -1) return result;

        result = try_level(level2, 2);
        if (result != -1) return result;

        if (verbose)
            std::cout << "  [BFS] No server found for Task #" << task.id << "\n";
        return -1;
    }
};
