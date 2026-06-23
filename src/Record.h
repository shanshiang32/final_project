#pragma once

#include <string>
#include <vector>
struct BadLineInfo
{
    int lineNumber;
    std::string message;
};

struct Record
{
    std::string type;                 // 0: CONCEPT / EXERCISE / BUG
    std::string time;                 // 1: YYYY-MM-DD
    std::string title;                // 2: 简短标题
    int difficulty;                   // 3: 1–5
    std::vector<std::string> tags;    // 4: 标签列表
    std::string note;                 // 5: 备注（可为空）
};

/*
 * loadRecords
 * ----------
 * 从 records.txt 中解析记录。
 *
 * @param filepath        records 文件路径
 * @param delimiter       字段分隔符（来自 config）
 * @param strict          是否启用严格模式
 * @param outRecords      输出解析成功的记录
 * @param badLines        坏行数量
 * @param badLineDetails  每条坏行的描述
 * @return                true 表示解析完成，false 表示失败
 */
bool loadRecords(
    const std::string& filepath,
    char delimiter,
    bool strict,
   std::vector<Record>& outRecords,
   int& badLines,
    std::vector<BadLineInfo>& badLineDetails
);
// 运算符重载声明
std::ostream& operator<<(std::ostream& os, const Record& r);
