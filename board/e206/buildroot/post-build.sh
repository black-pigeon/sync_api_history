#!/bin/sh
set -eu

TARGET_DIR="$1"
SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
ROOT_DIR="$(CDPATH= cd -- "${SCRIPT_DIR}/../../.." && pwd)"
BUILD_VERSION="$(git -C "${ROOT_DIR}" describe --abbrev=8 --dirty --always --tags 2>/dev/null || echo unknown)"
BUILD_CREATED_UTC="$(date -u +%Y-%m-%dT%H:%M:%SZ)"

mkdir -p "${TARGET_DIR}/etc" "${TARGET_DIR}/etc/default"

sed -i \
	-e 's|^ttyPS[01]::respawn:.*$|ttyPS0::respawn:/sbin/getty -L ttyPS0 115200 vt100|' \
	"${TARGET_DIR}/etc/inittab"

if ! grep -q '^ttyPS0::respawn:' "${TARGET_DIR}/etc/inittab"; then
	printf 'ttyPS0::respawn:/sbin/getty -L ttyPS0 115200 vt100\n' >> "${TARGET_DIR}/etc/inittab"
fi

cat > "${TARGET_DIR}/etc/network/interfaces" <<'EOF'
auto lo
iface lo inet loopback

auto eth0
iface eth0 inet static
	address 192.168.1.10
	netmask 255.255.255.0
	gateway 192.168.1.1
EOF

cat > "${TARGET_DIR}/etc/default/dropbear" <<'EOF'
DROPBEAR_ARGS=""
EOF

# Remove stale init script names left by earlier incremental builds.
rm -f "${TARGET_DIR}/etc/init.d/S46init-ad9361"
rm -f "${TARGET_DIR}/etc/init.d/S46init-gc080x"

cat > "${TARGET_DIR}/etc/e206-build-info" <<EOF
format=e206-rootfs-build-info-v1
board=e206
version=${BUILD_VERSION}
created_utc=${BUILD_CREATED_UTC}
EOF
