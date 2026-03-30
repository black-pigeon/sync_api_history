#!/bin/bash
set -euo pipefail

mk_file="${1:-}"

if [ -z "${mk_file}" ] || [ ! -f "${mk_file}" ]; then
	exit 0
fi

if grep -q 'DROPBEAR_CONF_ENV += LIBS="-lcrypt"' "${mk_file}"; then
	exit 0
fi

python3 - "${mk_file}" <<'PY'
from pathlib import Path
import sys

mk_path = Path(sys.argv[1])
text = mk_path.read_text()

anchor = """endif

ifeq ($(BR2_PACKAGE_DROPBEAR_LEGACY_CRYPTO),y)
"""

insert = """endif

ifeq ($(BR2_PACKAGE_LIBXCRYPT),y)
DROPBEAR_DEPENDENCIES += libxcrypt
DROPBEAR_CONF_ENV += LIBS="-lcrypt"
endif

ifeq ($(BR2_PACKAGE_DROPBEAR_LEGACY_CRYPTO),y)
"""

if anchor not in text:
    raise SystemExit(f"expected anchor not found in {mk_path}")

mk_path.write_text(text.replace(anchor, insert, 1))
PY
