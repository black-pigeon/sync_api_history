#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
BIN="${BUILD_DIR}/t510_ai_gui"

IFACE=""
PCI_ADDR="${IQ_TAXI_DPDK_PCI_ADDR:-}"
LOCAL_IP="${IQ_TAXI_DPDK_LOCAL_IP:-192.168.10.10}"
REMOTE_IP="192.168.10.3"
CORELIST="${IQ_TAXI_DPDK_CORELIST:-1-2}"
IOVA_MODE="${IQ_TAXI_DPDK_IOVA_MODE:-va}"
HUGEPAGES="${T510_AI_DPDK_HUGEPAGES:-1024}"
MTU="${IQ_TAXI_DPDK_MTU:-9000}"
NUM_MBUFS="${IQ_TAXI_DPDK_NUM_MBUFS:-16384}"
NO_HUGE="${IQ_TAXI_DPDK_NO_HUGE:-0}"
RUN_AS_ROOT=1

usage() {
  cat <<EOF
Usage: $(basename "$0") [options]

Options:
  --iface <name>        Linux interface to derive the PCI address from
  --pci <addr>          DPDK PCI address, for example 0000:01:00.0
  --local-ip <ip>       Local DPDK IPv4 address (default: ${LOCAL_IP})
  --remote-ip <ip>      GUI default remote IP context only (default: ${REMOTE_IP})
  --corelist <list>     DPDK lcore list (default: ${CORELIST})
  --iova-mode <mode>    DPDK IOVA mode: va or pa (default: ${IOVA_MODE})
  --hugepages <count>   2MB hugepages to reserve (default: ${HUGEPAGES})
  --mtu <bytes>         DPDK MTU (default: ${MTU})
  --num-mbufs <count>   DPDK mbuf pool size (default: ${NUM_MBUFS})
  --no-huge             Force DPDK no-huge mode
  --no-sudo             Do not re-run through sudo
  -h, --help            Show this help

Examples:
  $(basename "$0") --iface enp1s0f0 --local-ip 192.168.10.10
  $(basename "$0") --pci 0000:01:00.0
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --iface)
      IFACE="${2:?--iface requires a value}"
      shift 2
      ;;
    --pci)
      PCI_ADDR="${2:?--pci requires a value}"
      shift 2
      ;;
    --local-ip)
      LOCAL_IP="${2:?--local-ip requires a value}"
      shift 2
      ;;
    --remote-ip)
      REMOTE_IP="${2:?--remote-ip requires a value}"
      shift 2
      ;;
    --corelist)
      CORELIST="${2:?--corelist requires a value}"
      shift 2
      ;;
    --iova-mode)
      IOVA_MODE="${2:?--iova-mode requires a value}"
      shift 2
      ;;
    --hugepages)
      HUGEPAGES="${2:?--hugepages requires a value}"
      shift 2
      ;;
    --mtu)
      MTU="${2:?--mtu requires a value}"
      shift 2
      ;;
    --num-mbufs)
      NUM_MBUFS="${2:?--num-mbufs requires a value}"
      shift 2
      ;;
    --no-huge)
      NO_HUGE=1
      shift
      ;;
    --no-sudo)
      RUN_AS_ROOT=0
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "Unknown option: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

need_cmd() {
  command -v "$1" >/dev/null 2>&1 || {
    echo "Missing required command: $1" >&2
    exit 1
  }
}

need_cmd ip
need_cmd awk

if [[ -n "${IFACE}" ]]; then
  if [[ ! -e "/sys/class/net/${IFACE}" ]]; then
    echo "Interface not found: ${IFACE}" >&2
    exit 1
  fi
  PCI_ADDR="$(basename "$(readlink -f "/sys/class/net/${IFACE}/device")")"
fi

if [[ -z "${PCI_ADDR}" ]]; then
  echo "DPDK PCI address is required. Use --iface <name> or --pci <addr>." >&2
  echo "Candidate interfaces:" >&2
  for dev in /sys/class/net/*; do
    [[ -e "${dev}/device" ]] || continue
    name="$(basename "${dev}")"
    pci="$(basename "$(readlink -f "${dev}/device")")"
    addr="$(cat "${dev}/address" 2>/dev/null || true)"
    printf '  %-16s pci=%s mac=%s\n' "${name}" "${pci}" "${addr}" >&2
  done
  exit 1
fi

if [[ ! -x "${BIN}" ]]; then
  echo "GUI binary not found: ${BIN}" >&2
  echo "Build it first:" >&2
  echo "  ${ROOT_DIR}/tools/build_release.sh" >&2
  exit 1
fi

reserve_hugepages() {
  [[ "${NO_HUGE}" == "0" ]] || return 0
  [[ -w /proc/sys/vm/nr_hugepages ]] || return 0

  mkdir -p /mnt/huge
  if ! mountpoint -q /mnt/huge; then
    mount -t hugetlbfs nodev /mnt/huge 2>/dev/null || true
  fi

  current="$(awk '/HugePages_Total:/ { print $2 }' /proc/meminfo)"
  if [[ "${current:-0}" -lt "${HUGEPAGES}" ]]; then
    echo "${HUGEPAGES}" > /proc/sys/vm/nr_hugepages
  fi
}

if [[ "${RUN_AS_ROOT}" == "1" && "${EUID}" -ne 0 ]]; then
  no_huge_arg=()
  if [[ "${NO_HUGE}" == "1" ]]; then
    no_huge_arg=(--no-huge)
  fi
  exec sudo --preserve-env=DISPLAY,XAUTHORITY,WAYLAND_DISPLAY,XDG_RUNTIME_DIR,DBUS_SESSION_BUS_ADDRESS \
    env \
      T510_AI_DPDK_LAUNCHED=1 \
      IQ_TAXI_DPDK_PCI_ADDR="${PCI_ADDR}" \
      IQ_TAXI_DPDK_LOCAL_IP="${LOCAL_IP}" \
      IQ_TAXI_DPDK_CORELIST="${CORELIST}" \
      IQ_TAXI_DPDK_IOVA_MODE="${IOVA_MODE}" \
      IQ_TAXI_DPDK_MTU="${MTU}" \
      IQ_TAXI_DPDK_NUM_MBUFS="${NUM_MBUFS}" \
      IQ_TAXI_DPDK_NO_HUGE="${NO_HUGE}" \
      T510_AI_DPDK_HUGEPAGES="${HUGEPAGES}" \
      "$0" --pci "${PCI_ADDR}" --local-ip "${LOCAL_IP}" --remote-ip "${REMOTE_IP}" \
           --corelist "${CORELIST}" --iova-mode "${IOVA_MODE}" \
           --hugepages "${HUGEPAGES}" --mtu "${MTU}" \
           --num-mbufs "${NUM_MBUFS}" "${no_huge_arg[@]}" --no-sudo
fi

reserve_hugepages

echo "Starting T510-AI GUI with DPDK:"
echo "  pci       = ${PCI_ADDR}"
echo "  local_ip  = ${LOCAL_IP}"
echo "  remote_ip = ${REMOTE_IP}"
echo "  corelist  = ${CORELIST}"
echo "  iova_mode = ${IOVA_MODE}"
echo "  mtu       = ${MTU}"
echo "  mbufs     = ${NUM_MBUFS}"
echo "  no_huge   = ${NO_HUGE}"
grep -E 'HugePages_Total|HugePages_Free|Hugepagesize' /proc/meminfo || true

export IQ_TAXI_DPDK_PCI_ADDR="${PCI_ADDR}"
export IQ_TAXI_DPDK_LOCAL_IP="${LOCAL_IP}"
export IQ_TAXI_DPDK_CORELIST="${CORELIST}"
export IQ_TAXI_DPDK_IOVA_MODE="${IOVA_MODE}"
export IQ_TAXI_DPDK_MTU="${MTU}"
export IQ_TAXI_DPDK_NUM_MBUFS="${NUM_MBUFS}"
export IQ_TAXI_DPDK_NO_HUGE="${NO_HUGE}"

exec "${BIN}"
