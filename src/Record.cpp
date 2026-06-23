#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <ostream> 
#include <sstream> 
#include <algorithm>
#include <utility>
#include "Exceptions.h"
#include "Record.h"
#include <unordered_set>

// ---------- 工具函数 ----------
static std::string trim(const std::string& s)
{
    auto start = s.find_first_not_of(" \t");
    if (start == std::string::npos)
        return "";

    auto end = s.find_last_not_of(" \t");
    return s.substr(start, end - start + 1);
}

// ---------- 主函数 ----------
bool loadRecords(
    const std::string& filepath,
    char delimiter,
    bool strict,
   std::vector<Record>& outRecords,
   int& badLines,
    std::vector<BadLineInfo>& badLineDetails
)
{
    // 初始化输出参数
    badLines = 0;
    outRecords.clear();
    badLineDetails.clear();

    // ① 打开文件
    std::ifstream file(filepath);
    if (!file.is_open())
    {
        throw ParseError("cannot open records file: " + filepath);
    }

    std::string line;
    int lineNo = 0;

    // ② 逐行读取
    while (std::getline(file, line))
    {
        ++lineNo;

        // ③ 空行直接跳过
        if (line.empty())
            continue;

        // ④ 字段拆分
        std::vector<std::string> fields;
        std::stringstream ss(line);
        std::string field;

        while (std::getline(ss, field, delimiter))
        {
            fields.push_back(field);
        }
        //行尾分隔符不会生成空字段
        if (!line.empty() && line.back() == delimiter)
        {
            fields.push_back("");
        }
        // ⑤ 字段数量检查
        if (fields.size() != 6)
        {
            ++badLines;
           badLineDetails.push_back({lineNo,
               "expected 6 fields, got " + std::to_string(fields.size())
            });

           if (strict)
                return false;
            else
                continue;
        }

        // ⑥ 字段合法性校验

        // 6.1 trim
        for (auto& f : fields)
        {
            f = trim(f);
        }

        // 6.2 type 校验
        const std::string& type = fields[0];
        if (type != "CONCEPT" &&
            type != "EXERCISE" &&
            type != "BUG")
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "invalid record type: '" + type + "'"});

            if (strict)
                return false;
            else
                continue;
        }
        // 6.3 校验 time（fields[1]）
        const std::string& time = fields[1];

        // 长度检查
        if (time.size() != 10)
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "invalid time format (expected YYYY-MM-DD): '" + time + "'"});
            if (strict) return false;
            else continue;
        }

        // 连字符位置检查
        if (time[4] != '-' || time[7] != '-')
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "invalid time format (expected YYYY-MM-DD): '" + time + "'"});
            if (strict) return false;
            else continue;
        }

        // 拆分段
        std::string yearStr  = time.substr(0, 4);
        std::string monthStr = time.substr(5, 2);
        std::string dayStr   = time.substr(8, 2);

        // 是否全为数字
        auto isDigits = [](const std::string& s) {
            return std::all_of(s.begin(), s.end(),
                               [](unsigned char c) { return std::isdigit(c); });
        };

        if (!isDigits(yearStr) || !isDigits(monthStr) || !isDigits(dayStr))
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "time contains non-digit characters: '" + time + "'"});
            if (strict) return false;
            else continue;
        }

        int year  = std::stoi(yearStr);
        int month = std::stoi(monthStr);
        int day   = std::stoi(dayStr);

        // 年份粗略检查（防止明显不合理）
        if (year < 1900 || year > 2100)
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "invalid year in time: '" + time + "'"});
            if (strict) return false;
            else continue;
        }

        // 月份范围
        if (month < 1 || month > 12)
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "invalid month in time: '" + time + "'"});
            if (strict) return false;
            else continue;
        }

        // 日期粗检查
        if (day < 1 || day > 31)
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "invalid day in time: '" + time + "'"});
            if (strict) return false;
            else continue;
        }
        // 6.4 校验 title（fields[2]）
        const std::string& title = fields[2];
        if (title.empty())
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "title must not be empty"});

            if (strict)
                return false;
            else
                continue;
        }
        // 6.4 校验 difficulty（fields[3]）
        const std::string& diffStr = fields[3];

        // 空检查
        if (diffStr.empty())
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "difficulty must not be empty"});
            if (strict) return false;
            else continue;
        }

        // 是否全是数字（复用前面的 lambda）
        if (!isDigits(diffStr))
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "difficulty must be an integer, got: '" + diffStr + "'"});
            if (strict) return false;
            else continue;
        }

        int difficulty = std::stoi(diffStr);

        // 范围检查
        if (difficulty < 1 || difficulty > 5)
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "difficulty must be between 1 and 5, got: " +
               std::to_string(difficulty)
            });
            if (strict) return false;
            else continue;
        }
        // 6.5 校验 tags（fields[4]）
        const std::string& tagsStr = fields[4];

        if (tagsStr.empty())
        {
            ++badLines;
            badLineDetails.push_back({lineNo,
                "tags must not be empty"});
            if (strict) return false;
            else continue;
        }

        auto isValidTag = [](const std::string& t) {
            return std::all_of(t.begin(), t.end(),
                               [](unsigned char c) {
                                   return std::isalnum(c) ||
                                          c == '_' ||
                                          c == '-';
                               });
        };

        std::unordered_set<std::string> uniqueTags;
        std::stringstream tagStream(tagsStr);
        std::string tag;

        bool tagError = false;   //  标记

        while (std::getline(tagStream, tag, ','))
        {
            tag = trim(tag);

            if (tag.empty() || !isValidTag(tag))
            {
                ++badLines;
                badLineDetails.push_back({lineNo,
                    "invalid tag name: '" + tag + "'"});

                if (strict)
                    return false;

                tagError = true;   // 标记错误
                break;             // 跳出内层循环
            }

            uniqueTags.insert(tag);
        }

        //  关键：检查是否需要跳过整行
        if (tagError)
            continue;
        // 6.6 组装 Record（所有校验已通过）
        Record rec;
        rec.type = fields[0];          // type
        rec.time = fields[1];          // time
        rec.title = fields[2];         // title
        rec.difficulty = difficulty;   // 已校验过的 difficulty
        rec.note = fields[5];          // note（可为空）

        // tags：unordered_set → vector
        rec.tags.assign(uniqueTags.begin(), uniqueTags.end());

        outRecords.push_back(rec);
        
    }

    return true;
}
std::ostream& operator<<(std::ostream& os, const Record& r)
{
    os << "[" << r.type << "] "
       << r.time << " | "
       << r.title << " | diff=" << r.difficulty
       << " | tags=";
    for (size_t i = 0; i < r.tags.size(); ++i)
    {
        if (i > 0) os << ",";
        os << r.tags[i];
    }
    os << " | note=" << r.note;
    return os;
}
