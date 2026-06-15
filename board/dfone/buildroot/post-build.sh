#!/bin/sh
set -eu

TARGET_DIR="$1"
ROOT_PASS_HASH='$6$dfone-root$91WGrFhSENI5Jz9i/hkxoUMZ9LAj9YQkCebF6cCDjtS1uUuEpPAwOlc3IwZhHuzmtfyEX/W2SYrnJl9D/erCW/'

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
iface eth0 inet dhcp
EOF

if [ -f "${TARGET_DIR}/etc/shadow" ]; then
	if grep -q '^root:' "${TARGET_DIR}/etc/shadow"; then
		sed -i "s|^root:[^:]*:|root:${ROOT_PASS_HASH}:|" "${TARGET_DIR}/etc/shadow"
	else
		printf 'root:%s:0:0:99999:7:::\n' "${ROOT_PASS_HASH}" >> "${TARGET_DIR}/etc/shadow"
	fi
fi

cat > "${TARGET_DIR}/etc/default/dropbear" <<'EOF'
# Dropbear SSH server configuration.
#
# Keep password login enabled for root during DFONE bring-up/service access.
# Do not add -s or -g here; those options disable password authentication.
DROPBEAR_ARGS=""
EOF
