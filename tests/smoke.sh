#!/usr/bin/env bash
set -u

echo "[test] running loogal smoke test"

FIXTURE_DIR="tests/fixtures/scan_case"
mkdir -p "$FIXTURE_DIR/nested"
printf "fake png" > "$FIXTURE_DIR/sample.png"
printf "fake jpg" > "$FIXTURE_DIR/nested/photo.jpg"
printf "notes" > "$FIXTURE_DIR/notes.txt"

./loogal where
WHERE_RC=$?

JSON_OUTPUT="$(./loogal where --json)"
JSON_RC=$?
echo "$JSON_OUTPUT"

./loogal health
HEALTH_RC=$?

HEALTH_JSON="$(./loogal health --json)"
HEALTH_JSON_RC=$?
echo "$HEALTH_JSON"

./loogal learn "$FIXTURE_DIR"
LEARN_RC=$?

LEARN_JSON="$(./loogal learn "$FIXTURE_DIR" --json)"
LEARN_JSON_RC=$?
echo "$LEARN_JSON"

./loogal places
PLACES_RC=$?

PLACES_JSON="$(./loogal places --json)"
PLACES_JSON_RC=$?
echo "$PLACES_JSON"

LOG_FILE="$HOME/.local/share/loogal/logs/loogal.jsonl"
RECORDS_FILE="$HOME/.local/share/loogal/records.jsonl"
CURRENT_RECORDS_DIR="$HOME/.local/share/loogal/records/by_id"
PLACES_FILE="$HOME/.local/share/loogal/places.jsonl"
CURRENT_PLACES_DIR="$HOME/.local/share/loogal/places/by_id"

[ -f "$LOG_FILE" ] || { echo "[test:error] log file missing"; exit 1; }
[ -f "$RECORDS_FILE" ] || { echo "[test:error] history records file missing"; exit 1; }
[ -d "$CURRENT_RECORDS_DIR" ] || { echo "[test:error] current records directory missing"; exit 1; }
[ -f "$PLACES_FILE" ] || { echo "[test:error] places history file missing"; exit 1; }
[ -d "$CURRENT_PLACES_DIR" ] || { echo "[test:error] current places directory missing"; exit 1; }

if [ "$WHERE_RC" -ne 0 ] || [ "$JSON_RC" -ne 0 ] || [ "$HEALTH_RC" -ne 0 ] || [ "$HEALTH_JSON_RC" -ne 0 ]; then
    echo "[test:error] one or more base commands failed"
    exit 1
fi

if [ "$LEARN_RC" -ne 0 ] || [ "$LEARN_JSON_RC" -ne 0 ]; then
    echo "[test:error] learn command failed"
    exit 1
fi

if [ "$PLACES_RC" -ne 0 ] || [ "$PLACES_JSON_RC" -ne 0 ]; then
    echo "[test:error] places command failed"
    exit 1
fi

echo "$LEARN_JSON" | grep -q "\"command\":\"learn\"" || {
    echo "[test:error] learn --json missing command field"
    exit 1
}

echo "$LEARN_JSON" | grep -q "\"status\":\"ok\"" || {
    echo "[test:error] learn --json missing ok status"
    exit 1
}

LEARN_JSON_LINES="$(printf "%s\n" "$LEARN_JSON" | wc -l)"
if [ "$LEARN_JSON_LINES" -ne 1 ]; then
    echo "[test:error] learn --json should emit exactly one JSON line, got $LEARN_JSON_LINES"
    exit 1
fi

printf "%s\n" "$LEARN_JSON" | grep -q "\"command\":\"remember\"" && {
    echo "[test:error] learn --json leaked remember JSON"
    exit 1
}

printf "%s\n" "$LEARN_JSON" | grep -q "\"command\":\"scan\"" && {
    echo "[test:error] learn --json leaked scan JSON"
    exit 1
}

echo "$PLACES_JSON" | grep -q "$FIXTURE_DIR" || {
    echo "[test:error] places --json missing learned fixture dir"
    exit 1
}

grep -R "\"path\":\"$FIXTURE_DIR/sample.png\"" "$CURRENT_RECORDS_DIR" >/dev/null || {
    echo "[test:error] current records missing sample.png after learn"
    exit 1
}

grep -R "\"is_image\":true" "$CURRENT_RECORDS_DIR" >/dev/null || {
    echo "[test:error] current records missing image entries after learn"
    exit 1
}

FIXTURE_PLACE_COUNT="$(grep -R "\"path\":\"$FIXTURE_DIR\"" "$CURRENT_PLACES_DIR" | wc -l)"

if [ "$FIXTURE_PLACE_COUNT" -ne 1 ]; then
    echo "[test:error] expected deduped current place count 1, got $FIXTURE_PLACE_COUNT"
    exit 1
fi

tail -n 250 "$LOG_FILE" | grep -q "\"type\":\"learn_start\"" || {
    echo "[test:error] logs missing learn_start event"
    exit 1
}

tail -n 250 "$LOG_FILE" | grep -q "\"type\":\"learn_stop\"" || {
    echo "[test:error] logs missing learn_stop event"
    exit 1
}

tail -n 250 "$LOG_FILE" | grep -q "\"type\":\"scan_image\"" || {
    echo "[test:error] logs missing scan_image event during learn"
    exit 1
}

echo "[test:ok] smoke test passed"
echo "[test:ok] learned places:"
./loogal places
echo "[test:ok] latest logs:"
tail -n 14 "$LOG_FILE"
