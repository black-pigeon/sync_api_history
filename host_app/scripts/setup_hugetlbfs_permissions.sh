#!/usr/bin/env bash
set -euo pipefail

TARGET_USER="${1:-wcc}"

if ! id "${TARGET_USER}" >/dev/null 2>&1; then
    echo "user not found: ${TARGET_USER}" >&2
    exit 1
fi

TARGET_UID="$(id -u "${TARGET_USER}")"
TARGET_GID="$(id -g "${TARGET_USER}")"
OVERRIDE_DIR="/etc/systemd/system/dev-hugepages.mount.d"
OVERRIDE_FILE="${OVERRIDE_DIR}/override.conf"
TMPFILES_DIR="/etc/tmpfiles.d"
TMPFILES_FILE="${TMPFILES_DIR}/hugepages.conf"

mkdir -p "${OVERRIDE_DIR}"
mkdir -p "${TMPFILES_DIR}"

cat > "${OVERRIDE_FILE}" <<EOF2
[Mount]
Options=mode=0770,uid=${TARGET_UID},gid=${TARGET_GID},pagesize=2M
EOF2

cat > "${TMPFILES_FILE}" <<EOF2
z /dev/hugepages 0770 ${TARGET_USER} ${TARGET_USER} -
EOF2

systemctl daemon-reload

if mountpoint -q /dev/hugepages; then
    rm -f /dev/hugepages/rtemap_* 2>/dev/null || true
    systemctl restart dev-hugepages.mount || true
else
    systemctl start dev-hugepages.mount
fi

systemd-tmpfiles --create "${TMPFILES_FILE}"

echo "Configured /dev/hugepages for user ${TARGET_USER} (${TARGET_UID}:${TARGET_GID})"
stat -c '%a %U %G %n' /dev/hugepages
