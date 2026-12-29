#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <cstdio>
namespace Ftl::Plugin {
struct FileIn { std::string_view bytes; mutable std::string err;
  void error(int, const char* m) const { err = m; } };
struct Out { std::string code; void declare(const std::string& s) { code += s; } };
struct Plugin { const char* name; std::vector<const char*> providers; void (*provide)(const FileIn&, Out&); };
}
#define FTLC_PLUGIN(...) static const Ftl::Plugin::Plugin g_plugin = __VA_ARGS__;
