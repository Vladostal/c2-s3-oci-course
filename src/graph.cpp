#include "job.h"
#include <queue>
#include <set>
#include <stdexcept>
#include <unordered_map>

void checkGraph(std::vector<Job> &jobs) {
    int n = jobs.size();
    std::unordered_map<std::string, int> id;

    std::unordered_map<std::string, std::vector<int>> groups;

    if (n == 0) {
        throw std::runtime_error("Нет задач");
    }

    for (int i = 0; i < n; i++) {
        if (jobs[i].name.empty() || jobs[i].command.empty()) {
            throw std::runtime_error("Укажите имя и команду задачи");
        }
        if (id.count(jobs[i].name)) {
            throw std::runtime_error("Повтор задачи: " + jobs[i].name);
        }
        id[jobs[i].name] = i;
        if (!jobs[i].barrier.empty()) {
            groups[jobs[i].barrier].push_back(i);
        }
    }

    std::vector<std::vector<int>> graph(n);
    std::vector<int> degree(n);
    std::queue<int> ready;
    bool finish = false;

    for (int i = 0; i < n; i++) {
        std::set<int> parents;
        for (const std::string &name : jobs[i].after) {
            if (!id.count(name)) {
                throw std::runtime_error("Неизвестная задача: " + name);
            }

            int v = id[name];
            if (jobs[v].barrier.empty()) {
                parents.insert(v);
            } else {
                const std::vector<int> &group = groups[jobs[v].barrier];
                parents.insert(group.begin(), group.end());
            }

            graph[v].push_back(i);
            graph[i].push_back(v);
        }

        for (int v : parents) {
            jobs[v].next.push_back(i);
        }
        jobs[i].count = parents.size();
        degree[i] = jobs[i].count;
        if (degree[i] == 0) {
            ready.push(i);
        }
    }

    for (const Job &job : jobs) {
        if (job.next.empty()) {
            finish = true;
        }
    }
    if (ready.empty() || !finish) {
        throw std::runtime_error("Цикл: нет начальной или конечной задачи");
    }

    int total = 0;
    while (!ready.empty()) {
        int v = ready.front();
        ready.pop();
        total++;

        for (int u : jobs[v].next) {
            degree[u]--;
            if (degree[u] == 0) {
                ready.push(u);
            }
        }
    }

    if (total != n) {
        throw std::runtime_error("Цикл в графе");
    }

    std::vector<bool> used(n, false);
    used[0] = true;
    ready.push(0);
    total = 0;

    while (!ready.empty()) {
        int v = ready.front();
        ready.pop();
        total++;

        for (int u : graph[v]) {
            if (!used[u]) {
                used[u] = true;
                ready.push(u);
            }
        }
    }

    if (total != n) {
        throw std::runtime_error("Граф несвязный");
    }
}
