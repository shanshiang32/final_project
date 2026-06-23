#include <iostream>
#include <string>
#include <memory>
#include <unordered_set>
#include <unordered_map>
#include <fstream>
#include <algorithm>
#include "Record.h"
#include "Stats.h"
#include <sstream>
#include "ReportFormatter.h"
#include "Exceptions.h"
// 鍑芥暟澹版槑
void loadConfigFile(
    const std::string& filepath,
    std::unordered_map<std::string, std::string>& config,
    const std::unordered_set<std::string>& validKeys
);
static std::string trim(const std::string& s)
{
    auto start = s.find_first_not_of(" \t");
    if (start == std::string::npos) return "";
    auto end = s.find_last_not_of(" \t");
    return s.substr(start, end - start + 1);
}
int main(int argc, char* argv[])
{
    // 鈶?鍙傛暟鏁伴噺妫€鏌?
    if (argc != 5)
    {
        std::cerr << "Error: need exactly 4 arguments.\n";
        std::cerr << "Usage: " << argv[0]
                  << " name=value name=value name=value name=value\n";
        return 1;
    }

    // 鈶?鍛戒护琛屽弬鏁板悎娉?key
    std::unordered_set<std::string> validNames = {
        "config",
        "records",
        "report",
        "export"
    };

    // 鈶?瑙ｆ瀽鍛戒护琛屽弬鏁?
    std::unordered_map<std::string, std::string> config;

    for (int i = 1; i <= 4; ++i)
    {
        std::string arg = argv[i];

        size_t eqPos = arg.find('=');
        if (eqPos == std::string::npos)
        {
            std::cerr << "Error: invalid argument format: "
                      << arg << '\n';
            std::cerr << "Each argument must be name=value\n";
            return 1;
        }

        std::string name  = arg.substr(0, eqPos);
        std::string value = arg.substr(eqPos + 1);

        if (validNames.count(name) == 0)
        {
            std::cerr << "Error: unknown parameter name: "
                      << name << '\n';
            std::cerr << "Valid names are: "
                      << "config, records, report, export\n";
            return 1;
        }

        if (config.count(name) == 1)
        {
            std::cerr << "Error: duplicate parameter name: "
                      << name << '\n';
            return 1;
        }

        config[name] = value;
    }

    // 鈶?config 鏂囦欢璺緞
    std::string configFilePath = config["config"];

    // 鈶?config 鏂囦欢涓厑璁哥殑 key
    std::unordered_set<std::string> validFileKeys = {
    "seed",
    "required_types",
    "sort_by",
    "sort_order",
    "report_format",
    "strict",
    "student_id",
    "delimiter"
};

    // 鈶?鍔犺浇 config 鏂囦欢
    try {
        loadConfigFile(configFilePath, config, validFileKeys);
    } catch (const ConfigError& e) {
        std::cerr << "Config error: " << e.what() << '\n';
        return 1;
    }
    
    // 校验 config 字段值合法性
    {
        std::unordered_set<std::string> validDelims = {"|", ";"};
        std::string delim = config["delimiter"];
        if (delim.empty() || validDelims.count(delim) == 0)
        {
            std::cerr << "Config error: delimiter must be '|' or ';'\n";
            return 1;
        }

        std::string rf = config["report_format"];
        if (rf != "text" && rf != "kvblock")
        {
            std::cerr << "Config error: report_format must be 'text' or 'kvblock'\n";
            return 1;
        }

        std::string so = config["sort_order"];
        if (so != "asc" && so != "desc")
        {
            std::cerr << "Config error: sort_order must be 'asc' or 'desc'\n";
            return 1;
        }

        std::string sb = config["sort_by"];
        std::unordered_set<std::string> validSortBy = {"time", "difficulty", "type"};
        if (validSortBy.count(sb) == 0)
        {
            std::cerr << "Config error: sort_by must be 'time', 'difficulty', or 'type'\n";
            return 1;
        }

        std::string strictVal = config["strict"];
        if (strictVal != "true" && strictVal != "false")
        {
            std::cerr << "Config error: strict must be 'true' or 'false'\n";
            return 1;
        }

        std::string reqStr = config["required_types"];
        if (!reqStr.empty())
        {
            std::stringstream rs(reqStr);
            std::string rtype;
            while (std::getline(rs, rtype, ','))
            {
                rtype = trim(rtype);
                if (rtype != "CONCEPT" && rtype != "EXERCISE" && rtype != "BUG")
                {
                    std::cerr << "Config error: invalid required_type '" << rtype << "'\n";
                    return 1;
                }
            }
        }
    }
    // 鈶?鍔犺浇 records.txt
    std::string recordsPath = config["records"];
    char delimiter = config["delimiter"][0];
    bool strict = (config["strict"] == "true");

    std::vector<Record> records;
    int badLines;
    std::vector<BadLineInfo> badLineDetails;

    try {
        if (!loadRecords(recordsPath, delimiter, strict,
                         records, badLines, badLineDetails)) {
            std::cerr << "Failed to load records (strict mode)\n";
            return 1;
        }
    } catch (const ParseError& e) {
        std::cerr << "Parse error: " << e.what() << '\n';
        return 1;
    }

    //鍒拌繖閲岋紝records 宸茬粡鍙敤
    // 鉁?缁熻
    auto stats = computeStats(records);
    // 鈶?妫€鏌?required_types
    std::vector<std::string> missingRequiredTypes;
    std::string reqStr = config["required_types"];

    if (!reqStr.empty())
    {
        std::stringstream rs(reqStr);
        std::string reqType;

        while (std::getline(rs, reqType, ','))
        {
            reqType = trim(reqType);

            auto it = stats.countByType.find(reqType);
            if (it == stats.countByType.end() || it->second == 0)
            {
                missingRequiredTypes.push_back(reqType);
            }
        }
    }

    // 鈶?鍒涘缓鎶ュ憡鏍煎紡鍖栧櫒锛堝鎬侊級
    std::unique_ptr<ReportFormatter> formatter;

    std::string reportFormat = config["report_format"];
    if (reportFormat == "kvblock")
    {
        formatter = std::make_unique<KvBlockFormatter>();
    }
    else
    {
        formatter = std::make_unique<TextFormatter>();
    }




    // 鈶?鐢熸垚 report.txt
    int seed = std::stoi(config["seed"]);
    std::string studentId = config["student_id"];
    int totalRecords = static_cast<int>(records.size());

    if (!formatter->format(
            stats,
            studentId,
            seed,
            totalRecords,
            badLines,
            missingRequiredTypes,
            badLineDetails,
            config["report"]
        ))
    {
        std::cerr << "Failed to write report\n";
        return 1;
    }

    // 鈶?鐢熸垚 export.txt
    // ===============================

    std::string exportPath = config["export"];
    std::string sortBy = config["sort_by"];
    std::string sortOrder = config["sort_order"];

    // 澶嶅埗涓€浠?records锛堜笉鐮村潖鍘熼『搴忥級
    std::vector<Record> exportRecords = records;

    // 鎸?sort_by 鎺掑簭
    std::stable_sort(exportRecords.begin(), exportRecords.end(),
        [&](const Record& a, const Record& b) {
            bool less = false;

            if (sortBy == "type")
            {
                less = a.type < b.type;
            }
            else if (sortBy == "time")
            {
                less = a.time < b.time;
            }
            else if (sortBy == "difficulty")
            {
                less = a.difficulty < b.difficulty;
            }
            else if (sortBy == "title")
            {
                less = a.title < b.title;
            }

            return (sortOrder == "asc") ? less : !less;
        });

    // 鍐欏嚭 export.txt
    std::ofstream exp(exportPath);
    if (!exp.is_open())
    {
        std::cerr << "Failed to open export file: " << exportPath << '\n';
        return 1;
    }

    for (const auto& r : exportRecords)
    {
        exp << r.type << delimiter
            << r.time << delimiter
            << r.title << delimiter
            << r.difficulty << delimiter;

        // tags 鐢ㄩ€楀彿鎷兼帴
        for (size_t i = 0; i < r.tags.size(); ++i)
        {
            if (i > 0) exp << ',';
            exp << r.tags[i];
        }

        exp << delimiter << r.note << '\n';
    }

}

// 鍑芥暟瀹炵幇
void loadConfigFile(
    const std::string& filepath,
    std::unordered_map<std::string, std::string>& config,
    const std::unordered_set<std::string>& validKeys
)
{
    std::ifstream file(filepath);
    if (!file.is_open())
    {
        throw ConfigError("cannot open config file: " + filepath);
    }

    std::string line;
    int lineNo = 0;

    while (std::getline(file, line))
    {
        ++lineNo;

        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);

        if (line.empty())
            continue;

        if (line[0] == '#')
            continue;

        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos)
        {
            throw ConfigError("invalid config at line "
                + std::to_string(lineNo) + ": " + line);
        }

        std::string key   = line.substr(0, eqPos);
        std::string value = line.substr(eqPos + 1);
        key   = trim(key);
        value = trim(value);

        if (validKeys.count(key) == 0)
        {
            throw ConfigError("unknown config key: " + key);
        }

        if (config.count(key) == 1)
        {
            throw ConfigError("duplicate config key: " + key);
        }

        config[key] = value;
    }

}
