# Learning Portfolio Processor

## Development Environment
- OS: Windows 11
- Compiler: MinGW-w64 g++ 8.1.0
- Standard: C++17

## Build
`
g++ -std=c++17 src/main.cpp src/Record.cpp src/stats.cpp src/ReportFormatter.cpp -o portfolio
`

## Usage
`
portfolio config=<config> records=<records> report=<report> export=<export>
`

## C++ Feature Location Table

| Feature | File | Class/Function |
|---------|------|---------------|
| Abstract base class + derived | ReportFormatter.h/.cpp | ReportFormatter, TextFormatter, KvBlockFormatter |
| Runtime polymorphism | main.cpp | make_unique<TextFormatter> / <KvBlockFormatter> |
| Custom exceptions | Exceptions.h | ConfigError, ParseError |
| File I/O | main.cpp, Record.cpp, ReportFormatter.cpp | loadConfigFile, loadRecords, format() |
| Operator overloading | Record.h/.cpp | operator<<(ostream&, const Record&) |
| Template | TopK.h | topK<Key, Value> |
| STL containers | multiple files | vector, map, unordered_map, unordered_set, array |
| STL algorithms | Record.cpp, ReportFormatter.cpp, main.cpp | stable_sort, all_of, sort |
