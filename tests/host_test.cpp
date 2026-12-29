#include "../plugins/csvdata/csvdata.cpp"
#include <fstream>
#include <iostream>
#include <sstream>
int main(int, char** argv) {
    std::stringstream ss; ss << std::ifstream(argv[1]).rdbuf();
    std::string t = ss.str();
    Ftl::Plugin::FileIn in{t, ""}; Ftl::Plugin::Out out;
    g_plugin.provide(in, out);
    if (!in.err.empty()) { std::cout << "ERROR: " << in.err << "\n"; return 1; }
    std::cout << out.code; return 0;
}
