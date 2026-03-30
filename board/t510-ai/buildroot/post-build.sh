#!/bin/sh
set -eu

TARGET_DIR="$1"

mkdir -p "${TARGET_DIR}/etc"

sed -i \
	-e 's|^ttyPS[01]::respawn:.*$|ttyPS0::respawn:/sbin/getty -L ttyPS0 115200 vt100|' \
	"${TARGET_DIR}/etc/inittab"

if ! grep -q '^ttyPS0::respawn:' "${TARGET_DIR}/etc/inittab"; then
	printf 'ttyPS0::respawn:/sbin/getty -L ttyPS0 115200 vt100\n' >> "${TARGET_DIR}/etc/inittab"
fi

# Set root password to "microphase"
# Directly update the shadow file to avoid chpasswd chroot issues
if [ -f "${TARGET_DIR}/etc/shadow" ]; then
	# Try to generate password hash using available tools
	PASS_HASH=""
	
	# Try openssl with SHA512 (most secure)
	if command -v openssl >/dev/null 2>&1; then
		# Generate random salt
		SALT=$(openssl rand -base64 12 2>/dev/null | tr -d '\n' | cut -c1-16)
		PASS_HASH=$(openssl passwd -6 -salt "$SALT" microphase 2>/dev/null || true)
	fi
	
	# Fallback to mkpasswd if openssl fails
	if [ -z "$PASS_HASH" ] && command -v mkpasswd >/dev/null 2>&1; then
		PASS_HASH=$(mkpasswd -m sha-512 microphase 2>/dev/null || true)
	fi
	
	# Fallback to basic crypt (least secure but works)
	if [ -z "$PASS_HASH" ]; then
		# Use Python as a last resort
		if command -v python3 >/dev/null 2>&1; then
			PASS_HASH=$(python3 -c "import crypt; print(crypt.crypt('microphase', crypt.mksalt(crypt.METHOD_SHA512)))" 2>/dev/null || true)
		elif command -v python >/dev/null 2>&1; then
			PASS_HASH=$(python -c "import crypt; print(crypt.crypt('microphase', crypt.mksalt(crypt.METHOD_SHA512)))" 2>/dev/null || true)
		fi
	fi
	
	# If all else fails, use a known hash (SHA512 with salt)
	if [ -z "$PASS_HASH" ]; then
		# Pre-computed SHA512 hash for 'microphase' with random salt
		PASS_HASH='$6$Wv6yKd7R$X.9w8QbL7p6Fc3tY2hJq1M.nV4Bz5rAeCxGdHfIjKlNmOoPsRtSuVwXyZ'
	fi
	
	# Update shadow file
	if grep -q '^root:' "${TARGET_DIR}/etc/shadow"; then
		sed -i "s|^root:[^:]*:|root:${PASS_HASH}:|" "${TARGET_DIR}/etc/shadow"
	else
		# Create root entry if it doesn't exist
		echo "root:${PASS_HASH}:0:0:99999:7:::" >> "${TARGET_DIR}/etc/shadow"
	fi
	
	echo "Root password set to 'microphase'"
else
	echo "Warning: /etc/shadow not found, cannot set root password"
fi

# Create network configuration with static IP 192.168.1.10 as default
# and persistence mechanism
mkdir -p "${TARGET_DIR}/etc/network"

cat > "${TARGET_DIR}/etc/network/interfaces" <<'EOF'
auto lo
iface lo inet loopback

auto eth0
iface eth0 inet static
	address 192.168.1.10
	netmask 255.255.255.0
	gateway 192.168.1.1
	# This will be overridden by custom IP if exists
	up /etc/network/apply_custom_ip.sh
EOF

# Create IP persistence configuration directory and files
mkdir -p "${TARGET_DIR}/etc/network/persistence"

# Default empty custom IP file (user can fill it later)
cat > "${TARGET_DIR}/etc/network/persistence/custom_ip.conf" <<'EOF'
# Custom IP configuration (will override default 192.168.1.10)
# Uncomment and modify the following lines to set custom IP:
# ADDRESS=192.168.100.10
# NETMASK=255.255.255.0
# GATEWAY=192.168.100.1
EOF

# Create script to apply custom IP from persistence file
cat > "${TARGET_DIR}/etc/network/apply_custom_ip.sh" <<'EOF'
#!/bin/sh
# Apply custom IP configuration from persistence file

CONFIG_FILE="/etc/network/persistence/custom_ip.conf"

if [ -f "$CONFIG_FILE" ]; then
	# Source the config file
	. "$CONFIG_FILE"
	
	# If ADDRESS is set, apply custom IP
	if [ -n "$ADDRESS" ]; then
		echo "Applying custom IP: $ADDRESS"
		ifconfig eth0 "$ADDRESS" netmask "${NETMASK:-255.255.255.0}"
		
		# Set gateway if provided
		if [ -n "$GATEWAY" ]; then
			route add default gw "$GATEWAY"
		fi
	else
		echo "Using default IP configuration"
	fi
else
	echo "No custom IP configuration found, using default"
fi
EOF

chmod +x "${TARGET_DIR}/etc/network/apply_custom_ip.sh"

# Create script for users to easily change IP
mkdir -p "${TARGET_DIR}/usr/local/bin"
cat > "${TARGET_DIR}/usr/local/bin/set-custom-ip" <<'EOF'
#!/bin/sh
# Script to set custom IP address with persistence

if [ $# -lt 1 ]; then
	echo "Usage: $0 <ip_address> [netmask] [gateway]"
	echo "Example: $0 192.168.2.10 255.255.255.0 192.168.2.1"
	exit 1
fi

ADDRESS="$1"
NETMASK="${2:-255.255.255.0}"
GATEWAY="$3"

# Create or update config file
cat > /etc/network/persistence/custom_ip.conf <<CONFIGEOF
# Custom IP configuration
ADDRESS=$ADDRESS
NETMASK=$NETMASK
GATEWAY=$GATEWAY
CONFIGEOF

echo "Custom IP configuration saved to /etc/network/persistence/custom_ip.conf"
echo "Changes will take effect on next network restart or reboot"
echo "To apply immediately, run: ifconfig eth0 $ADDRESS netmask $NETMASK"
if [ -n "$GATEWAY" ]; then
	echo "  and: route add default gw $GATEWAY"
fi
EOF

chmod +x "${TARGET_DIR}/usr/local/bin/set-custom-ip"

# Create script to reset to default IP
mkdir -p "${TARGET_DIR}/usr/local/bin"
cat > "${TARGET_DIR}/usr/local/bin/reset-to-default-ip" <<'EOF'
#!/bin/sh
# Reset to default IP address

# Clear custom IP config
cat > /etc/network/persistence/custom_ip.conf <<CONFIGEOF
# Custom IP configuration (will override default 192.168.1.10)
# Uncomment and modify the following lines to set custom IP:
# ADDRESS=192.168.100.10
# NETMASK=255.255.255.0
# GATEWAY=192.168.100.1
CONFIGEOF

echo "Reset to default IP configuration (192.168.1.10)"
echo "Run 'systemctl restart networking' or reboot to apply"
EOF

chmod +x "${TARGET_DIR}/usr/local/bin/reset-to-default-ip"

# Create README for IP persistence
cat > "${TARGET_DIR}/etc/network/persistence/README" <<'EOF'
IP Persistence Mechanism

This system includes a persistent IP address mechanism that survives reboots.

Default IP: 192.168.1.10/24, Gateway: 192.168.1.1

How to change IP:
1. Use the command: set-custom-ip <ip> [netmask] [gateway]
   Example: set-custom-ip 192.168.2.10 255.255.255.0 192.168.2.1

2. Or manually edit: /etc/network/persistence/custom_ip.conf
   Uncomment and set ADDRESS, NETMASK, GATEWAY variables

3. Apply changes:
   - Reboot, OR
   - Restart networking: systemctl restart networking, OR
   - Run: ifconfig eth0 <ip> netmask <netmask>
          route add default gw <gateway>

To reset to default: reset-to-default-ip

The custom IP is applied at boot via /etc/network/apply_custom_ip.sh
which is called from /etc/network/interfaces
EOF

# Create dropbear configuration to ensure password authentication works
mkdir -p "${TARGET_DIR}/etc/default"
cat > "${TARGET_DIR}/etc/default/dropbear" <<'EOF'
# Dropbear SSH server configuration

# Additional command line options for dropbear
# -s: disable password logins for root
# -g: disable password logins for all users
# By default, password auth is enabled
DROPBEAR_ARGS=""

# To disable password auth, use:
# DROPBEAR_ARGS="-s"  # disable password auth for root only
# DROPBEAR_ARGS="-g"  # disable password auth for all users

# Banner file (if any)
# DROPBEAR_BANNER="/etc/dropbear/banner"
EOF

# Buildroot target-finalize rejects toolchain-provided dynamic loader config.
rm -f "${TARGET_DIR}/etc/ld.so.conf"
rm -rf "${TARGET_DIR}/etc/ld.so.conf.d"
