#include "job.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

std::string trim(const std::string &s) {
    size_t left = s.find_first_not_of(" \t\r");
    if (left == std::string::npos) {
        return "";
    }
    size_t right = s.find_last_not_of(" \t\r");
    return s.substr(left, right - left + 1);
}

std::vector<Job> readJobs(const std::string &path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Не удалось открыть " + path);
    }

    std::vector<Job> jobs;
    std::string line;
    std::unordered_set<std::string> keys;

    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') {
            continue;
        }

        if (line[0] == '[' && line.back() == ']') {
            Job job;
            job.name = trim(line.substr(1, line.size() - 2));
            jobs.push_back(job);
            keys.clear();
            continue;
        }

        size_t pos = line.find('=');
        if (jobs.empty() || pos == std::string::npos) {
            throw std::runtime_error("Ошибка в строке: " + line);
        }

        Job &job = jobs.back();
        std::string key = trim(line.substr(0, pos));
        std::string value = trim(line.substr(pos + 1));

        if (value.empty() || !keys.insert(key).second) {
            throw std::runtime_error("Ошибка поля: " + key);
        }

        if (key == "command") {
            job.command = value;
        } else if (key == "barrier") {
            job.barrier = value;
        } else if (key == "after") {
            std::istringstream input(value);
            std::string name;
            if (value.back() == ',') {
                throw std::runtime_error("Пустая зависимость");
            }
            while (std::getline(input, name, ',')) {
                job.after.push_back(trim(name));
            }
        } else {
            throw std::runtime_error("Неизвестное поле: " + key);
        }
    }

    if (file.bad()) {
        throw std::runtime_error("Ошибка чтения файла");
    }
    return jobs;
}
