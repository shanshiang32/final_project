#include "Stats.h"

PortfolioStats computeStats(const std::vector<Record>& records)
{
    PortfolioStats stats{};

    for (const auto& r : records)
    {
        // ① type 计数
        stats.countByType[r.type]++;

        // ② difficulty 分布
        if (r.difficulty >= 1 && r.difficulty <= 5)
        {
            stats.difficultyHist[r.difficulty]++;
        }

        // ③ tag 频率
        for (const auto& tag : r.tags)
        {
            stats.tagFrequency[tag]++;
        }
    }

    return stats;
}