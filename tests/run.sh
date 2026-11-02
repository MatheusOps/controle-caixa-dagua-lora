#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
test_binary="$(mktemp)"
trap 'rm -f "$test_binary"' EXIT
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined,address -Iinclude tests/policy_test.cpp -o "$test_binary"
ASAN_OPTIONS=detect_leaks=0 "$test_binary"
for role in 1 2 3; do
  g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined,address \
    -DNODE_ROLE="$role" -Itests/stubs -Iinclude tests/firmware_test.cpp -lcrypto -o "$test_binary"
  ASAN_OPTIONS=detect_leaks=0 "$test_binary"
done
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined,address \
  -DNODE_ROLE=3 -DRELAY_BENCH_TEST=1 -Itests/stubs -Iinclude tests/firmware_test.cpp -lcrypto -o "$test_binary"
ASAN_OPTIONS=detect_leaks=0 "$test_binary"
