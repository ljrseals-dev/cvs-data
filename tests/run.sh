#!/bin/sh
# Host-side tests with a stub plugin.h. Needs g++ (C++20). Does not need FTLC.
set -e; cd "$(dirname "$0")"
g++ -std=c++20 -Wall -Wextra -Istub -I. host_test.cpp -o /tmp/csvdata_host
t=$(mktemp -d)
/tmp/csvdata_host ../examples/prices.csv > $t/ok.h
printf '#include "ok.h"\nstatic_assert(csv::rows==3&&csv::cols==4);static_assert(csv::close[2]==11.0);static_assert(csv::data[1][0]==10.8);int main(){}\n' > $t/ok.cpp
g++ -std=c++20 -I$t -fsyntax-only $t/ok.cpp && echo "PASS valid csv compiles + values"
printf 'a,b\n' > $t/empty.csv
/tmp/csvdata_host $t/empty.csv > $t/e.h
printf '#include "e.h"\nstatic_assert(csv::rows==0&&csv::cols==2);int main(){}\n' > $t/e.cpp
g++ -std=c++20 -I$t -fsyntax-only $t/e.cpp && echo "PASS header-only csv (0 rows)"
check() { printf "$2" > $t/bad.csv; out=$(/tmp/csvdata_host $t/bad.csv || true)
  case "$out" in *"$3"*) echo "PASS $1";; *) echo "FAIL $1: $out"; exit 1;; esac; }
check "empty file"     ''                  "file is empty"
check "bad header"     '1a,b\n1,2\n'       "identifiers"
check "reserved name"  'rows,b\n1,2\n'     "reserved"
check "duplicate"      'a,a\n1,2\n'        "duplicate"
check "ragged row"     'a,b\n1\n'          "different number"
check "non-number"     'a,b\n1,x\n'        "finite number"
check "NaN"            'a,b\n1,nan\n'      "finite number"
check "inf"            'a,b\n1,1e999\n'    "finite number"
