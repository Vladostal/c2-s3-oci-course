#include "job.h"
#include <cerrno>
#include <charconv>
#include <csignal>
#include <iostream>
#include <queue>
#include <spawn.h>
#include <sys/wait.h>
#include <unordered_map>

extern char **environ;

pid_t startJob(const Job &job) {
    posix_spawnattr_t attr;
    if (posix_spawnattr_init(&attr) != 0) {
        return -1;
    }

    char shell[] = "sh";
    char option[] = "-c";
    std::string command = job.command;
    char *args[] = {shell, option, command.data(), nullptr};
    pid_t pid = -1;

    if (posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETPGROUP) != 0 ||
        posix_spawnattr_setpgroup(&attr, 0) != 0 ||
        posix_spawn(&pid, "/bin/sh", nullptr, &attr, args, environ) != 0) {
        pid = -1;
    }

    posix_spawnattr_destroy(&attr);
    return pid;
}

void stopJobs(const std::unordered_map<pid_t, int> &running) {
    for (const std::pair<const pid_t, int> &item : running) {
        kill(-item.first, SIGKILL);
    }
    for (const std::pair<const pid_t, int> &item : running) {
        while (waitpid(item.first, nullptr, 0) == -1 && errno == EINTR) {
        }
    }
}

bool runJobs(std::vector<Job> &jobs, int limit) {
    std::unordered_map<pid_t, int> running;
    std::queue<int> ready;

    for (int i = 0; i < (int) jobs.size(); i++) {
        if (jobs[i].count == 0) {
            ready.push(i);
        }
    }

    while (!ready.empty() || !running.empty()) {
        int status = 0;
        pid_t pid = 0;

        if (!running.empty()) {
            int flags = 0;
            if (!ready.empty() && (int) running.size() < limit) {
                flags = WNOHANG;
            }

            pid = waitpid(-1, &status, flags);
            if (pid == -1) {
                if (errno == EINTR) {
                    continue;
                }
                stopJobs(running);
                std::cerr << "Ошибка ожидания процесса\n";
                return false;
            }
        }

        if (pid == 0) {
            int i = ready.front();
            ready.pop();
            pid = startJob(jobs[i]);
            if (pid == -1) {
                stopJobs(running);
                std::cerr << "Ошибка запуска: " << jobs[i].name << "\n";
                return false;
            }

            running[pid] = i;
            std::cout << "Старт " << jobs[i].name << std::endl;
            continue;
        }

        Job &job = jobs[running.at(pid)];
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            stopJobs(running);
            std::cerr << "Ошибка задачи " << job.name << "\n";
            return false;
        }

        running.erase(pid);
        std::cout << "Готово " << job.name << std::endl;
        for (int v : job.next) {
            jobs[v].count--;
            if (jobs[v].count == 0) {
                ready.push(v);
            }
        }
    }

    return true;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        std::cerr << "Укажите файл INI и число процессов\n";
        return 1;
    }

    std::string s = argv[2];
    int limit = 0;
    std::from_chars_result res = std::from_chars(s.data(), s.data() + s.size(), limit);
    if (res.ec != std::errc() || res.ptr != s.data() + s.size() || limit < 1) {
        std::cerr << "Лимит должен быть целым положительным числом\n";
        return 1;
    }

    try {
        std::vector<Job> jobs = readJobs(argv[1]);
        checkGraph(jobs);
        if (!runJobs(jobs, limit)) {
            return 1;
        }
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }

    return 0;
}
