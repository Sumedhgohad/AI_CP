#include "models.h"
#include "priority_queue.h"
#include "astar.h"
#include "bfs.h"

#include <iostream>
#include <iomanip>
#include <vector>
#include <map>
#include <random>
#include <string>
#include <algorithm>

#ifdef _WIN32
  #include <windows.h>
#else
  #include <thread>
  #include <chrono>
#endif

// ── Colors ─────────────────────────────────────────────────
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define WHITE   "\033[97m"

void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
#endif
}

void divider(char c = '-', int w = 60) {
    std::cout << "  " << std::string(w, c) << "\n";
}

void section(const std::string& title) {
    std::cout << "\n";
    divider('=');
    std::cout << BOLD << CYAN << "  " << title << RESET << "\n";
    divider('=');
}

// ── DataCenter ─────────────────────────────────────────────
class DataCenter {
public:
    std::vector<Server>  servers;
    std::map<int, Task>  tasks;
    int task_counter = 0;

    int total_assigned    = 0;
    int total_failed      = 0;
    int total_reallocated = 0;

    AStarScheduler  astar;
    BFSReallocator  bfs;
    std::mt19937    rng{42};

    DataCenter(int n) {
        double ram_opts[] = {16, 32, 64};
        for (int i = 0; i < n; i++) {
            Server s;
            s.id        = i;
            s.total_cpu = 100.0;
            s.total_ram = ram_opts[i % 3];
            servers.push_back(s);
        }
    }

    Task make_task() {
        Task t;
        t.id           = ++task_counter;
        t.cpu_required = 5  + rng() % 36;
        t.ram_required = 1  + rng() % 8;
        int r = rng() % 10;
        t.priority     = (r < 2) ? 1 : (r < 7) ? 2 : 3;
        t.duration     = 3  + rng() % 13;
        return t;
    }

    // Assign task to a server by ID
    void assign(Task& t, int server_id) {
        Server& s = servers[server_id];
        s.used_cpu += t.cpu_required;
        s.used_ram += t.ram_required;
        s.task_ids.push_back(t.id);
        if (s.load_score() > 80) s.status = ServerStatus::OVERLOADED;
        t.status          = TaskStatus::RUNNING;
        t.assigned_server = server_id;
        total_assigned++;
        tasks[t.id] = t;
    }

    // Print server status table
    void print_servers() {
        std::cout << "\n";
        std::cout << BOLD << CYAN;
        std::cout << "  " << std::left
                  << std::setw(10) << "SERVER"
                  << std::setw(12) << "STATUS"
                  << std::setw(12) << "CPU USED"
                  << std::setw(12) << "RAM USED"
                  << std::setw(10) << "LOAD"
                  << std::setw(8)  << "TASKS"
                  << "\n" << RESET;
        divider('-', 60);
        for (const auto& s : servers) {
            std::string col = (s.status == ServerStatus::FAILED)     ? RED :
                              (s.status == ServerStatus::OVERLOADED)  ? YELLOW : GREEN;
            std::cout << col << "  "
                      << std::left
                      << std::setw(10) << ("SRV-" + std::to_string(s.id))
                      << std::setw(12) << s.status_str()
                      << std::setw(12) << (std::to_string((int)s.cpu_pct()) + "%")
                      << std::setw(12) << (std::to_string((int)s.ram_pct()) + "%")
                      << std::setw(10) << (std::to_string((int)s.load_score()) + "%")
                      << std::setw(8)  << s.task_ids.size()
                      << RESET << "\n";
        }
    }

    void print_stats() {
        int total = task_counter;
        double sr = total > 0 ? (double)total_assigned / total * 100.0 : 0;
        std::cout << "\n";
        divider('=');
        std::cout << BOLD << CYAN << "  SIMULATION RESULTS\n" << RESET;
        divider('=');
        std::cout << GREEN  << "  Total Tasks        : " << total            << "\n";
        std::cout << GREEN  << "  Assigned OK        : " << total_assigned   << "\n";
        std::cout << YELLOW << "  Reallocated        : " << total_reallocated<< "\n";
        std::cout << RED    << "  Failed             : " << total_failed     << "\n";
        std::cout << CYAN   << "  Success Rate       : " << std::fixed
                            << std::setprecision(1) << sr << "%\n" << RESET;
        divider('=');
    }
};

// ── MAIN ────────────────────────────────────────────────────
int main() {

    std::cout << BOLD << CYAN;
    divider('=');
    std::cout << "  AI DATA CENTER RESOURCE MANAGER\n";
    divider('=');
    std::cout << RESET;
    std::cout << "  Algorithms: Priority Queue + A* Search + BFS\n";
    std::cout << "  Servers: 5  |  Tasks: 10  |  Phases: 3\n";

    DataCenter dc(5);

    // ══════════════════════════════════════════════════════
    //  PHASE 1 — PRIORITY QUEUE + A* SCHEDULING
    // ══════════════════════════════════════════════════════
    section("PHASE 1 — TASK SCHEDULING  (Priority Queue + A*)");

    std::cout << CYAN;
    std::cout << "  HOW IT WORKS:\n";
    std::cout << "  Step 1 -> Tasks are pushed into a Priority Queue\n";
    std::cout << "            (HIGH priority tasks bubble to the top)\n";
    std::cout << "  Step 2 -> Tasks are popped one by one (highest first)\n";
    std::cout << "  Step 3 -> A* Search finds the best server for each task\n";
    std::cout << "            using f = g(load) + h(resource fit)\n";
    std::cout << RESET;

    // Generate 8 tasks and push into priority queue
    PriorityQueue pq;
    std::cout << "\n  >> Generating 8 tasks...\n";
    for (int i = 0; i < 8; i++) {
        Task t = dc.make_task();
        dc.tasks[t.id] = t;
        pq.push(t);
    }

    // Show queue before scheduling
    pq.print(true);
    sleep_ms(500);

    // Pop tasks by priority and schedule with A*
    std::cout << "\n  >> Scheduling tasks using A*...\n";
    while (!pq.empty()) {
        Task t = pq.pop();
        std::cout << "\n" << BOLD << WHITE;
        divider('-', 58);
        std::cout << "  TASK #" << t.id
                  << "  " << t.priority_label()
                  << "  CPU:" << (int)t.cpu_required << "%"
                  << "  RAM:" << (int)t.ram_required << "GB"
                  << RESET << "\n";

        int best = dc.astar.find_best_server(t, dc.servers, true);

        if (best == -1) {
            t.status = TaskStatus::FAILED;
            dc.total_failed++;
            dc.tasks[t.id] = t;
            std::cout << RED << "  [RESULT] Task #" << t.id << " FAILED — no server available\n" << RESET;
        } else {
            dc.assign(t, best);
            std::cout << GREEN << "  [RESULT] Task #" << t.id
                      << " -> SRV-" << best
                      << "  (Load now: " << std::fixed << std::setprecision(1)
                      << dc.servers[best].load_score() << "%)"
                      << RESET << "\n";
        }
        sleep_ms(300);
    }

    std::cout << "\n"; section("SERVER STATUS AFTER PHASE 1");
    dc.print_servers();
    sleep_ms(500);

    // ══════════════════════════════════════════════════════
    //  PHASE 2 — SERVER FAILURE + BFS REALLOCATION
    // ══════════════════════════════════════════════════════
    section("PHASE 2 — SERVER FAILURE + BFS REALLOCATION");

    std::cout << CYAN;
    std::cout << "  HOW IT WORKS:\n";
    std::cout << "  Step 1 -> Server 1 is marked as FAILED\n";
    std::cout << "  Step 2 -> Orphaned tasks need new servers\n";
    std::cout << "  Step 3 -> BFS explores servers level by level:\n";
    std::cout << "            Level 0: load < 40%  (try first)\n";
    std::cout << "            Level 1: load < 70%  (try second)\n";
    std::cout << "            Level 2: load > 70%  (last resort)\n";
    std::cout << RESET;

    sleep_ms(400);

    // Fail server 1
    Server& failed_srv = dc.servers[1];
    std::vector<int> orphans = failed_srv.task_ids;
    failed_srv.status   = ServerStatus::FAILED;
    failed_srv.used_cpu = 0;
    failed_srv.used_ram = 0;
    failed_srv.task_ids.clear();

    std::cout << "\n" << RED << BOLD;
    divider('!', 58);
    std::cout << "  !! SRV-1 HAS FAILED — "
              << orphans.size() << " task(s) need reallocation !!\n";
    divider('!', 58);
    std::cout << RESET;
    sleep_ms(400);

    // BFS reallocation for each orphaned task
    for (int tid : orphans) {
        if (dc.tasks.count(tid) && dc.tasks[tid].status == TaskStatus::RUNNING) {
            Task& t = dc.tasks[tid];
            std::cout << YELLOW << "\n  >> Reallocating Task #" << tid << "...\n" << RESET;

            // Remove from old server accounting
            t.status          = TaskStatus::PENDING;
            t.assigned_server = -1;

            int new_srv = dc.bfs.find_server(t, dc.servers, true);

            if (new_srv == -1) {
                t.status = TaskStatus::FAILED;
                dc.total_failed++;
                dc.tasks[tid] = t;
                std::cout << RED << "  [BFS] Task #" << tid << " could not be reallocated!\n" << RESET;
            } else {
                dc.assign(t, new_srv);
                dc.total_reallocated++;
                std::cout << GREEN << "  [BFS RESULT] Task #" << tid
                          << " -> SRV-" << new_srv
                          << "  (Load now: " << std::fixed << std::setprecision(1)
                          << dc.servers[new_srv].load_score() << "%)"
                          << RESET << "\n";
            }
            sleep_ms(300);
        }
    }

    std::cout << "\n"; section("SERVER STATUS AFTER PHASE 2");
    dc.print_servers();
    sleep_ms(500);

    // ══════════════════════════════════════════════════════
    //  PHASE 3 — RECOVERY + FINAL SCHEDULING
    // ══════════════════════════════════════════════════════
    section("PHASE 3 — SERVER RECOVERY + FINAL TASKS");

    std::cout << CYAN << "  SRV-1 comes back online. 4 new tasks arrive.\n";
    std::cout << "  Priority Queue + A* used again for scheduling.\n" << RESET;
    sleep_ms(300);

    // Recover server 1
    dc.servers[1].status   = ServerStatus::ONLINE;
    dc.servers[1].used_cpu = 0;
    dc.servers[1].used_ram = 0;
    dc.servers[1].task_ids.clear();
    std::cout << GREEN << "\n  [RECOVERY] SRV-1 is back ONLINE.\n" << RESET;

    // New batch with priority queue
    PriorityQueue pq2;
    for (int i = 0; i < 4; i++) {
        Task t = dc.make_task();
        dc.tasks[t.id] = t;
        pq2.push(t);
    }
    pq2.print(true);

    std::cout << "\n  >> Scheduling with A*...\n";
    while (!pq2.empty()) {
        Task t = pq2.pop();
        int best = dc.astar.find_best_server(t, dc.servers, false);
        if (best == -1) {
            dc.total_failed++;
            std::cout << RED << "  Task #" << t.id << " FAILED\n" << RESET;
        } else {
            dc.assign(t, best);
            std::cout << GREEN << "  Task #" << t.id
                      << "  " << t.priority_label()
                      << " -> SRV-" << best
                      << "  (Load: " << std::fixed << std::setprecision(1)
                      << dc.servers[best].load_score() << "%)"
                      << RESET << "\n";
        }
        sleep_ms(200);
    }

    std::cout << "\n"; section("FINAL SERVER STATUS");
    dc.print_servers();
    dc.print_stats();

    return 0;
}
