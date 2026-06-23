#include "ReportFormatter.h"
#include <fstream>
#include <algorithm>
#include <sstream>
#include "TopK.h"
// ============================================================
// TextFormatter::format
// ============================================================
bool TextFormatter::format(
    const PortfolioStats& stats,
    const std::string& studentId,
    int seed,
    int totalRecords,
    int badLines,
    const std::vector<std::string>& missingRequiredTypes,
    const std::vector<BadLineInfo>& badLineDetails,
    const std::string& reportPath
) const
{
    std::ofstream out(reportPath);
    if (!out.is_open())
        return false;

    // 鍩虹淇℃伅
    out << "student_id: " << studentId << '\n';
    out << "total_records: " << totalRecords << '\n';
    out << "bad_lines: " << badLines << "\n\n";

    // count_by_type
    out << "count_by_type:\n";
    for (const auto& [type, cnt] : stats.countByType)
    {
        out << "  " << type << ": " << cnt << '\n';
    }
    out << '\n';

    // difficulty_hist
    out << "difficulty_hist:\n";
    for (int d = 1; d <= 5; ++d)
    {
        out << "  " << d << ": " << stats.difficultyHist[d] << '\n';
    }
    out << '\n';

    // top_tags
    out << "top_tags:\n";
    std::vector<std::pair<std::string, int>> tags(
        stats.tagFrequency.begin(),
        stats.tagFrequency.end()
    );

    std::sort(tags.begin(), tags.end(),
        [](const auto& a, const auto& b) {
            if (a.second != b.second)
                return a.second > b.second;
            return a.first < b.first;
        });

    int topN = std::min(5, (int)tags.size());
    for (int i = 0; i < topN; ++i)
    {
        out << "  " << tags[i].first << ": " << tags[i].second << '\n';
    }
    out << '\n';

    // missing_required_types锛堜粎缂哄け鏃惰緭鍑猴級
    if (!missingRequiredTypes.empty())
    {
        out << "missing_required_types:\n";
        for (const auto& t : missingRequiredTypes)
            out << "  " << t << '\n';
        out << '\n';
    }

    // bad_line_details锛堜粎鍧忚鏃惰緭鍑猴級
    if (!badLineDetails.empty())
    {
        out << "bad_line_details:\n";
        for (const auto& bd : badLineDetails)
            out << "  line" << bd.lineNumber << ": \"" << bd.message << "\"\n";
        out << '\n';
    }

    // checksum锛堟渶鍚庝竴琛岋級
    out << "checksum: S" << seed
        << "-R" << totalRecords
        << "-B" << badLines << '\n';

    return true;
}

// ============================================================
// KvBlockFormatter::format
// ============================================================
bool KvBlockFormatter::format(
    const PortfolioStats& stats,
    const std::string& studentId,
    int seed,
    int totalRecords,
    int badLines,
    const std::vector<std::string>& missingRequiredTypes,
    const std::vector<BadLineInfo>& badLineDetails,
    const std::string& reportPath
) const
{
    std::ofstream out(reportPath);
    if (!out.is_open())
        return false;

    // 鍩虹瀛楁
    out << "student_id=" << studentId << '\n';
    out << "total_records=" << totalRecords << '\n';
    out << "bad_lines=" << badLines << '\n';

    // count_by_type
    for (const auto& [type, cnt] : stats.countByType)
    {
        out << "count_by_type." << type << "=" << cnt << '\n';
    }

    // difficulty_hist
    for (int d = 1; d <= 5; ++d)
    {
        out << "difficulty_hist." << d << "="
            << stats.difficultyHist[d] << '\n';
    }

    auto sortedTags = topK<std::string, int>(stats.tagFrequency, 5);
for (const auto& [tag, cnt] : sortedTags)
    out << "top_tags." << tag << "=" << cnt << '\n';

    // bad_line_details
    for (const auto& bd : badLineDetails)
    {
        out << "bad_line_details.line" << bd.lineNumber
            << "=\"" << bd.message << "\"\n";
    }

    // missing_required_types锛堜竴琛岋紝閫楀彿杩炴帴锛?
    if (!missingRequiredTypes.empty())
    {
        std::ostringstream oss;
        for (size_t i = 0; i < missingRequiredTypes.size(); ++i)
        {
            if (i > 0) oss << ",";
            oss << missingRequiredTypes[i];
        }
        out << "missing_required_types=" << oss.str() << '\n';
    }

    // checksum
    out << "checksum=S" << seed
        << "-R" << totalRecords
        << "-B" << badLines << '\n';

    return true;
}
