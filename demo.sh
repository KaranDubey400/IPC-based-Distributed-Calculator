────────────────────────────────────────────────────────
set -e
cd "$(dirname "$0")"


banner()  { echo -e "\n${C}${B}══  $1  ══${N}"; }
ok()      { echo -e "  ${G}✓${N}  $1"; }
section() { echo -e "\n${B}── $1 ──────────────────────────────────${N}"; }


if [[ ! -x ./server || ! -x ./client ]]; then
    echo -e "${Y}Building project...${N}"
    make
fi


rm -f history.log /tmp/calc_req.fifo /tmp/calc_rep.fifo

rm -f /dev/shm/calc_shm 2>/dev/null || true


banner "Starting Server"
./server &
SERVER_PID=$!
sleep 0.8
ok "Server PID = $SERVER_PID  (pipe + shm + TCP socket all active)"


expr_test() {
    local method="$1" expr="$2"
    printf "  ${B}[%-6s]${N} %-24s =>  " "$method" "$expr"
    printf '%s\nquit\n' "$expr" \
        | ./client "$method" 2>&1 \
        | grep -E '✓|✗' \
        | sed 's/^[[:space:]]*//'
}


section "IPC 1 — Named Pipe"
expr_test pipe "5 * 10"
expr_test pipe "100 / 4"
expr_test pipe "99 - 33"
expr_test pipe "1 / 0"


section "IPC 2 — POSIX Shared Memory + process-shared mutex"
expr_test shm "256 * 4"
expr_test shm "1024 / 32"
expr_test shm "0.1 + 0.2"
expr_test shm "9 / 0"


section "IPC 3 — TCP/IP Socket (port 5000)"
expr_test socket "3.14 * 2"
expr_test socket "-5 + 20"
expr_test socket "1000000 * 999"
expr_test socket "7 / 0"

banner "Stopping Server"
kill "$SERVER_PID" 2>/dev/null
wait "$SERVER_PID" 2>/dev/null
ok "Server stopped"


banner "history.log"
[[ -f history.log ]] && cat history.log || echo "  (log not found)"

echo ""
echo -e "${G}${B}Demo complete!${N}"
echo ""
