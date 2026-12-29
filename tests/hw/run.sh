#!/usr/bin/env bash
# Build examples/basic of every driver (or the ones named) for ESP32 and STM32 and print the sizes.
# Usage: VERINO_DIR=/path/to/verino tests/hw/run.sh [--write] [driver ...]
#   --write  store the sizes in each library.json (verino.size: whole example, flash/RAM bytes);
#            run `python $VERINO_DIR/tools/drivers.py index .` afterwards.
set -euo pipefail
cd "$(dirname "$0")"
: "${VERINO_DIR:?set VERINO_DIR to a Verino clone}"
export VERINO_DIR
write=0; [ "${1:-}" = "--write" ] && { write=1; shift; }
drivers=("$@")
failed=()   # goes on after a failure, so that one driver does not hide the next
rm -f sdkconfig.esp32dev   # generated; an old one would carry an older ESP-IDF's settings into the sizes
[ ${#drivers[@]} -gt 0 ] || drivers=($(ls ../../drivers))
for d in "${drivers[@]}"; do
  ls ../../drivers/$d/examples/basic/*.cpp > /dev/null 2>&1 || continue   # support libraries have no example
  export VR_DRIVER=$d VR_ARDUINO=no
  if grep -q '"arduino": true' "../../drivers/$d/library.json"; then VR_ARDUINO=yes; fi
  for e in esp32dev blackpill_f411ce; do
    # a driver for the ESP32 only (ws2812) has no STM32 example to build
    [ $e = esp32dev ] || grep -q '"ststm32"' "../../drivers/$d/library.json" || { echo "skip $d $e (platforms)"; continue; }
    log="/tmp/vr-drv-$d-$e.log"
    pio run -e "$e" > "$log" 2>&1 || { tail -40 "$log"; echo "FAIL $d $e"; failed+=("$d/$e"); continue; }
    flash=$(sed -n 's/^Flash:.*(used \([0-9]*\) bytes.*/\1/p' "$log")
    ram=$(sed -n 's/^RAM:.*(used \([0-9]*\) bytes.*/\1/p' "$log")
    echo "ok $d $e flash $flash ram $ram"
    if [ $write = 1 ]; then
      python3 - "../../drivers/$d/library.json" "$e" "$flash" "$ram" <<'PY'
import json, sys
p, env, flash, ram = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
m = json.load(open(p))
m["verino"].setdefault("size", {})[env] = {"flash": flash, "ram": ram}
open(p, "w").write(json.dumps(m, indent=2) + "\n")
PY
    fi
  done
done
[ ${#failed[@]} -eq 0 ] || { echo "FAILED: ${failed[*]}"; exit 1; }
