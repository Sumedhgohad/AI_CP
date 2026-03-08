#pragma once
#include <string>
#include <vector>

enum class ServerStatus { ONLINE, OVERLOADED, FAILED };
enum class TaskStatus   { PENDING, RUNNING, COMPLETED, FAILED };

// ── Task ──────────────────────────────────────────────────
struct Task {
    int    id;
    double cpu_required;
    double ram_required;
    int    priority;       // 1=HIGH, 2=MEDIUM, 3=LOW
    double duration;
    TaskStatus status       = TaskStatus::PENDING;
    int    assigned_server  = -1;

    std::string priority_label() const {
        if (priority == 1) return "[HIGH  ]";
        if (priority == 2) return "[MEDIUM]";
        return                    "[LOW   ]";
    }
};

// ── Server ────────────────────────────────────────────────
struct Server {
    int    id;
    double total_cpu  = 100.0;
    double total_ram  = 32.0;
    double used_cpu   = 0.0;
    double used_ram   = 0.0;
    ServerStatus status = ServerStatus::ONLINE;
    std::vector<int> task_ids;

    double avail_cpu()  const { return total_cpu - used_cpu; }
    double avail_ram()  const { return total_ram - used_ram; }
    double cpu_pct()    const { return (used_cpu / total_cpu) * 100.0; }
    double ram_pct()    const { return (used_ram / total_ram) * 100.0; }
    double load_score() const { return (cpu_pct() + ram_pct()) / 2.0; }

    bool can_handle(const Task& t) const {
        return status != ServerStatus::FAILED
            && avail_cpu() >= t.cpu_required
            && avail_ram() >= t.ram_required;
    }

    std::string status_str() const {
        if (status == ServerStatus::ONLINE)     return "ONLINE    ";
        if (status == ServerStatus::OVERLOADED) return "OVERLOADED";
        return                                         "FAILED    ";
    }
};
