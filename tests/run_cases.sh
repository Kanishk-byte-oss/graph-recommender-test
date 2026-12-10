#!/bin/sh
# Runs every input file with all three ranked methods and compares the output.
cd "$(dirname "$0")" || exit 1
pass=0; fail=0
for f in inputs/*.txt; do
  name=$(basename "$f")
  user=0
  [ "$name" = "04_hub.txt" ] && user=1
  for method in array hash brute; do
    out=$(../recommend "$f" "$user" -1 "$method" 2>&1)
    if [ "$out" = "$(cat "expected/$name")" ]; then pass=$((pass+1))
    else fail=$((fail+1)); echo "FAIL $name ($method)"; echo "$out"; fi
  done
done
echo "file cases: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
