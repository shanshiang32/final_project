#pragma once
#include <vector>
#include <map>
#include <algorithm>

template<typename Key, typename Value>
std::vector<std::pair<Key, Value>> topK(
    const std::map<Key, Value>& items,
    int k)
{
    std::vector<std::pair<Key, Value>> result(items.begin(), items.end());
    std::sort(result.begin(), result.end(),
        [](const auto& a, const auto& b) {
            if (a.second != b.second)
                return a.second > b.second;  // 按值降序
            return a.first < b.first;        // 值相同按 key 升序
        });

    if (k < (int)result.size())
        result.resize(k);
    return result;
}