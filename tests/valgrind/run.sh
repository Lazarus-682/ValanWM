#!/bin/sh

set -eu

PROJECT_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TEST_DIR="$PROJECT_ROOT/tests/valgrind"
RESULT_DIR="$PROJECT_ROOT/tests/results"
CONFIG="$TEST_DIR/config/init"

TEST_DISPLAY=:2
XEPHYR_PID=""

cleanup() {
    if [ -n "$XEPHYR_PID" ]; then
        kill "$XEPHYR_PID" 2>/dev/null || true
        wait "$XEPHYR_PID" 2>/dev/null || true
    fi
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

case "${1:-}" in
    ""|--valgrind)
        ;;
    *)
        echo "Usage: $0 [--valgrind]"
        exit 1
        ;;
esac

if [ ! -x "$PROJECT_ROOT/valanwm" ]; then
    echo "ValanWM binary not found. Run make first."
    exit 1
fi

if [ -e /tmp/.X2-lock ] || [ -S /tmp/.X11-unix/X2 ]; then
    echo "Display :2 is already in use."
    exit 1
fi

mkdir -p "$RESULT_DIR"

"$TEST_DIR/configure.sh"

# Start Xephyr with optional XRender support.
start_xephyr() {
    Xephyr "$TEST_DISPLAY" \
        -screen "${VALAN_TEST_SIZE:-1280x800}" \
        -resizeable \
        -nolisten tcp \
        "$@" \
        > "$RESULT_DIR/xephyr.log" 2>&1 &

    XEPHYR_PID=$!
}

case "${VALAN_TEST_XRENDER:-1}" in
    0)
        start_xephyr -extension RENDER
        ;;
    1)
        start_xephyr
        ;;
    *)
        echo "VALAN_TEST_XRENDER must be 0 or 1."
        exit 1
        ;;
esac

export DISPLAY="$TEST_DISPLAY"
export PATH="$PROJECT_ROOT:$PATH"

attempt=0

until xdpyinfo >/dev/null 2>&1; do
    attempt=$((attempt + 1))

    if [ "$attempt" -ge 50 ]; then
        echo "Xephyr failed to start."
        exit 1
    fi

    sleep 0.1
done

unset DBUS_SESSION_BUS_ADDRESS

if [ "${1:-}" = "--valgrind" ]; then

    dbus-run-session -- valgrind \
        --tool=memcheck \
        --leak-check=full \
        --show-leak-kinds=all \
        --track-origins=yes \
        --log-file="$RESULT_DIR/memcheck-%p.log" \
        "$PROJECT_ROOT/valanwm" -rc "$CONFIG"

else

    dbus-run-session -- \
        "$PROJECT_ROOT/valanwm" -rc "$CONFIG" \
        > "$RESULT_DIR/xephyr-debug.log" 2>&1

fi