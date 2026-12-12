#!/usr/bin/env bash
# Start the sccache server once, before the build asks for it from many jobs at once.
#
# sccache writes a small check object when its server starts. If the store
# refuses that write, the server stays read-only for the whole build: every
# compile misses, nothing is saved, and only the server's log says so. The
# bucket refuses the write when several servers start at the same moment
# ("Reduce your concurrent request rate for the same object").
set -u

log="${SCCACHE_ERROR_LOG:-}"
refused='storage write check failed'

refusals() {
    local n=""
    if [ -n "$log" ] && [ -f "$log" ]; then
        n="$(grep -c "$refused" "$log" || true)"
    fi
    echo "${n:-0}"
}

for attempt in 1 2 3 4 5; do
    sccache --stop-server > /dev/null 2>&1 || true
    before="$(refusals)"
    if ! sccache --start-server; then
        echo "sccache: the server did not start (attempt ${attempt})"
    elif [ "$(refusals)" = "$before" ]; then
        echo "sccache: server started, the cache takes writes"
        exit 0
    else
        echo "sccache: the store refused the write check (attempt ${attempt})"
    fi
    # a different wait on each runner, so legs that start together do not retry together
    sleep $((attempt * 4 + RANDOM % 8))
done

# the build still works, from a server that the first compile starts
echo "::warning::sccache: no writable cache after 5 attempts, this build saves nothing to it"
exit 0
