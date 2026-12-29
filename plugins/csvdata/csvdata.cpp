// csvdata: FTLC provider plugin. __import("table.csv") -> constexpr arrays.
// Header row = column names (C++ identifiers); remaining rows = finite numbers.
// Emits namespace csv { rows, cols, names[], data[rows][cols], and one double array per column }.
// Add `#include "csvdata/csvdata.cpp"` to plugins/ftlc_plugins.inc and run `sh plugins/build.sh`.
#include "plugin/plugin.h"

#include <cerrno>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace Ftl::Plugins::CsvData {
using namespace Ftl::Plugin;

static constexpr size_t kMaxCells = 1000000;

static std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : line) {
        if (c == ',') { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    for (auto& s : out) {
        size_t a = 0, b = s.size();
        while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
        while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
        s = s.substr(a, b - a);
    }
    return out;
}

static bool is_ident(const std::string& s) {
    if (s.empty()) return false;
    unsigned char c0 = static_cast<unsigned char>(s[0]);
    if (!(std::isalpha(c0) || c0 == '_')) return false;
    for (char c : s) {
        unsigned char u = static_cast<unsigned char>(c);
        if (!(std::isalnum(u) || u == '_')) return false;
    }
    return true;
}

static bool reserved(const std::string& s) {
    return s == "rows" || s == "cols" || s == "names" || s == "data";
}

static bool parse_num(const std::string& s, double& v) {
    if (s.empty()) return false;
    char* end = nullptr;
    errno = 0;
    double x = std::strtod(s.c_str(), &end);
    if (errno || !end || *end) return false;
    if (x != x || x > 1.7976931348623157e308 || x < -1.7976931348623157e308) return false;  // NaN / inf
    v = x;
    return true;
}

static std::string lit(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.17g", v);
    std::string s = b;
    if (s.find_first_of(".eE") == std::string::npos) s += ".0";
    return s;
}

static void provide(const FileIn& in, Out& out) {
    std::string text(in.bytes.data(), in.bytes.size());
    std::vector<std::string> lines;
    std::string cur;
    for (char c : text) {
        if (c == '\n') { lines.push_back(cur); cur.clear(); }
        else if (c != '\r') cur += c;
    }
    if (!cur.empty()) lines.push_back(cur);
    while (!lines.empty() && split(lines.back()).size() == 1 && split(lines.back())[0].empty()) lines.pop_back();

    if (lines.empty()) { in.error(0, "csvdata: file is empty (need a header row)"); return; }

    std::vector<std::string> names = split(lines[0]);
    for (size_t i = 0; i < names.size(); ++i) {
        if (!is_ident(names[i])) { in.error(0, "csvdata: header names must be C++ identifiers"); return; }
        if (reserved(names[i])) { in.error(0, "csvdata: header name is reserved (rows, cols, names, data)"); return; }
        for (size_t j = 0; j < i; ++j)
            if (names[j] == names[i]) { in.error(0, "csvdata: duplicate header name"); return; }
    }

    const size_t cols = names.size();
    const size_t rows = lines.size() - 1;
    if (cols * (rows ? rows : 1) > kMaxCells) { in.error(0, "csvdata: too many cells (limit 1,000,000)"); return; }

    std::vector<std::vector<double>> data;
    for (size_t r = 1; r < lines.size(); ++r) {
        std::vector<std::string> cells = split(lines[r]);
        if (cells.size() != cols) { in.error(0, "csvdata: row has a different number of columns than the header"); return; }
        std::vector<double> row(cols);
        for (size_t c = 0; c < cols; ++c)
            if (!parse_num(cells[c], row[c])) { in.error(0, "csvdata: cell is not a finite number"); return; }
        data.push_back(std::move(row));
    }

    std::string code = "namespace csv {\n";
    code += "inline constexpr unsigned long long rows = " + std::to_string(rows) + "ULL;\n";
    code += "inline constexpr unsigned long long cols = " + std::to_string(cols) + "ULL;\n";
    code += "inline constexpr const char* names[" + std::to_string(cols) + "] = {";
    for (size_t c = 0; c < cols; ++c) code += (c ? ", \"" : "\"") + names[c] + "\"";
    code += "};\n";

    const std::string n = std::to_string(rows ? rows : 1);  // zero-length arrays are ill-formed
    code += "inline constexpr double data[" + n + "][" + std::to_string(cols) + "] = {";
    for (size_t r = 0; r < rows; ++r) {
        code += r ? ",\n  {" : "\n  {";
        for (size_t c = 0; c < cols; ++c) code += (c ? ", " : "") + lit(data[r][c]);
        code += "}";
    }
    code += rows ? "\n};\n" : "};\n";

    for (size_t c = 0; c < cols; ++c) {
        code += "inline constexpr double " + names[c] + "[" + n + "] = {";
        for (size_t r = 0; r < rows; ++r) code += (r ? ", " : "") + lit(data[r][c]);
        code += "};\n";
    }
    code += "}\n";
    out.declare(code);
}

}  // namespace Ftl::Plugins::CsvData

FTLC_PLUGIN({
    .name = "csvdata",
    .providers = {".csv"},
    .provide = Ftl::Plugins::CsvData::provide,
});
