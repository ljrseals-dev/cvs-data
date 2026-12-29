__import("prices.csv");

constexpr double mean_close() {
    double s = 0;
    for (unsigned long long i = 0; i < csv::rows; ++i) s += csv::close[i];
    return s / csv::rows;
}
static_assert(csv::rows == 3 && csv::cols == 4);
static_assert(mean_close() > 10.9 && mean_close() < 11.1);

int main() { return 0; }
