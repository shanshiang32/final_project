#pragma once

#include <string>
#include <vector>
#include "Record.h"
#include "Stats.h"

// ===============================
// 抽象基类：报告格式化器
// ===============================
class ReportFormatter
{
public:
    virtual ~ReportFormatter() = default;

    virtual bool format(
        const PortfolioStats& stats,
        const std::string& studentId,
        int seed,
        int totalRecords,
        int badLines,
        const std::vector<std::string>& missingRequiredTypes,
        const std::vector<BadLineInfo>& badLineDetails,
        const std::string& reportPath
    ) const = 0;
};

// ===============================
// 派生类 1：普通文本格式
// ===============================
class TextFormatter : public ReportFormatter
{
public:
    TextFormatter() = default;

    bool format(
        const PortfolioStats& stats,
        const std::string& studentId,
        int seed,
        int totalRecords,
        int badLines,
        const std::vector<std::string>& missingRequiredTypes,
        const std::vector<BadLineInfo>& badLineDetails,
        const std::string& reportPath
    ) const override;
};

// ===============================
// 派生类 2：KV 块格式
// ===============================
class KvBlockFormatter : public ReportFormatter
{
public:
    KvBlockFormatter() = default;

    bool format(
        const PortfolioStats& stats,
        const std::string& studentId,
        int seed,
        int totalRecords,
        int badLines,
        const std::vector<std::string>& missingRequiredTypes,
        const std::vector<BadLineInfo>& badLineDetails,
        const std::string& reportPath
    ) const override;
};
