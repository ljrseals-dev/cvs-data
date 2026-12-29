# csvdata - FTLC provider plugin

`__import("prices.csv");` turns a numeric CSV into `constexpr` data, checked by FTLC at compile time.

Header row = column names (C++ identifiers). Cells = finite numbers. Emits in `namespace csv`:
`rows`, `cols`, `names[]`, `data[rows][cols]`, and one `double` array per column (`csv::close[i]`).
Reserved header names: `rows`, `cols`, `names`, `data`. Limit: 1,000,000 cells.

## Build
    cp -r plugins/csvdata /path/to/ftlc/plugins/
    echo '#include "csvdata/csvdata.cpp"' >> /path/to/ftlc/plugins/ftlc_plugins.inc
    cd /path/to/ftlc && sh plugins/build.sh && ./ftlc-plugins --plugins   # expect: csvdata
    ./ftlc-plugins -o sma examples/sma.cpp

If you also use physcache, put both `#include` lines in `ftlc_plugins.inc`.

## Status
`sh tests/run.sh` checks the parsing/code generation with g++ and a **stub** `plugin.h`. It has not been run
inside a real FTLC build, so the `FileIn`/`Out`/`error` signatures follow FTLC issue examples and may need small tweaks.
