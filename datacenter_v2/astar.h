#pragma once
#include "models.h"
#include <vector>
#include <queue>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <climits>

// ============================================================
//  AI COMPONENT 2 — A* SEARCH SCHEDULER
//
//  A* finds the BEST server for a task using:
//
//  f(server) = g(server) + h(server)
//
//  g(server) = COST so far = current load on server (%)
//              (how "expensive" this server already is to use)
//
//  h(server) = HEURISTIC = estimated future cost
//              based on how well resources match the task
//              (servers with just enough resources score better
//               than those with way too much or too little)
//
//  Lower f = better server (like finding shortest path,
//  but here we find the least-loaded, best-fit server)
// ============================================================

struct AStarNode {
    int    server_id;
    double f_score;   // f = g + h (lower is better)
    double g_score;   // actual cost (current load)
    double h_score;   // heuristic (resource fit)

    // Min-heap: lowest f_score wins
    bool operator>(const AStarNode& other) const {
        return f_score > other.f_score;
    }
};

class AStarScheduler {
public:

    int find_best_server(const Task& task,
                         const std::vector<Server>& servers,
                         bool verbose = true) {

        if (verbose) {
            std::cout << "\n  [A* SEARCH] Finding best server for Task #"
                      << task.id << "\n";
            std::cout << "  " << std::string(55, '-') << "\n";
            std::cout << "  " << std::left
                      << std::setw(10) << "SERVER"
                      << std::setw(14) << "g (load%)"
                      << std::setw(14) << "h (fit cost)"
                      << std::setw(14) << "f = g+h"
                      << "ELIGIBLE?\n";
            std::cout << "  " << std::string(55, '-') << "\n";
        }

        // Open list = min-heap of AStarNodes
        std::priority_queue<AStarNode,
                            std::vector<AStarNode>,
                            std::greater<AStarNode>> open_list;

        for (const auto& s : servers) {
            double g = compute_g(s);
            double h = compute_h(s, task);
            double f = g + h;
            bool   ok = s.can_handle(task);

            if (verbose) {
                std::cout << "  "
                          << std::setw(10) << ("SRV-" + std::to_string(s.id))
                          << std::setw(14) << std::fixed << std::setprecision(1) << g
                          << std::setw(14) << h
                          << std::setw(14) << f
                          << (ok ? "YES" : "NO  <- skipped") << "\n";
            }

            if (ok) {
                open_list.push({s.id, f, g, h});
            }
        }

        if (open_list.empty()) {
            if (verbose)
                std::cout << "  [A*] No eligible server found!\n";
            return -1;
        }

        // Pop the node with lowest f score — that's our winner
        AStarNode best = open_list.top();

        if (verbose) {
            std::cout << "  " << std::string(55, '-') << "\n";
            std::cout << "  [A*] WINNER -> SRV-" << best.server_id
                      << "  f=" << std::setprecision(2) << best.f_score
                      << "  (g=" << best.g_score
                      << " + h=" << best.h_score << ")\n";
        }

        return best.server_id;
    }

private:
    // g = actual cost = current server load (0-100)
    // Higher load = more expensive to use
    double compute_g(const Server& s) {
        return s.load_score();
    }

    // h = heuristic = how well resources FIT the task
    // Penalty if resources are tight (close to task requirement)
    // Reward if plenty of slack available
    double compute_h(const Server& s, const Task& task) {
        if (!s.can_handle(task)) return 9999.0;

        double cpu_slack = s.avail_cpu() - task.cpu_required;
        double ram_slack = s.avail_ram() - task.ram_required;

        // Normalize slack: less slack = higher heuristic cost
        double cpu_h = (1.0 - cpu_slack / s.total_cpu) * 50.0;
        double ram_h = (1.0 - ram_slack / s.total_ram) * 50.0;

        // Priority bonus: HIGH priority tasks prefer least loaded
        double pri_bonus = (task.priority == 1) ? -10.0 : 0.0;

        return (cpu_h + ram_h) / 2.0 + pri_bonus;
    }
};
