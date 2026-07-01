#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
package="${E206_QSPI_FRM:-${repo_root}/build/e206/firmware/e206-qspi.frm}"
host="${E206_HOST:-192.168.1.10}"
port="${E206_FW_PORT:-49312}"
reboot=0
command="update"

usage() {
    cat >&2 <<EOF
Usage: $0 [--package PATH] [--host IP] [--port PORT] [--reboot] [status]

Default package: ${package}
Default target:  ${host}:${port}
EOF
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --package|-f)
            package="${2:-}"
            shift 2
            ;;
        --host|-H)
            host="${2:-}"
            shift 2
            ;;
        --port|-p)
            port="${2:-}"
            shift 2
            ;;
        --reboot)
            reboot=1
            shift
            ;;
        status)
            command="status"
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            usage
            exit 2
            ;;
    esac
done

if [ "$command" = "status" ]; then
    exec "${repo_root}/scripts/e206_fw_tcp_update.py" \
        --host "$host" --port "$port" status
fi

args=("${repo_root}/scripts/e206_fw_tcp_update.py" --host "$host" --port "$port" update "$package")
if [ "$reboot" -eq 1 ]; then
    args+=(--reboot)
fi

exec "${args[@]}"
