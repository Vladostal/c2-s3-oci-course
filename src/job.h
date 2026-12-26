#pragma once

#include <string>
#include <vector>

struct Job {
    std::string name;
    std::string command;
    std::string barrier;
    std::vector<std::string> after;
    std::vector<int> next;
    int count = 0;
};

std::vector<Job> readJobs(const std::string &path);
void checkGraph(std::vector<Job> &jobs);
