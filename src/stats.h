#pragma once

#include <map>
#include <array>
#include <vector>
#include "Record.h"

struct PortfolioStats
{
    std::map<std::string, int> countByType;
    std::array<int, 6> difficultyHist{};   // 下标 1–5 使用
    std::map<std::string, int> tagFrequency;
};

PortfolioStats computeStats(const std::vector<Record>& records);