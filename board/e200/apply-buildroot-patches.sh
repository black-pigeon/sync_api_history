#!/bin/bash
set -e

BOARD_DIR="$(cd "$(dirname "$0")" && pwd)"
PATCH_DIR="$BOARD_DIR/patches/buildroot"
BUILDROOT_DIR="$1"

if [ -z "$BUILDROOT_DIR" ]; then
    echo "Usage: $0 <buildroot-source-dir>"
    exit 1
fi

if [ ! -d "$BUILDROOT_DIR" ]; then
    echo "Error: Buildroot directory '$BUILDROOT_DIR' does not exist"
    exit 1
fi

if [ -d "$PATCH_DIR" ]; then
    for patch_file in $(find "$PATCH_DIR" -name "*.patch" -type f | sort); do
        echo "Applying patch: $(basename "$patch_file")"
        if patch -p1 -N --dry-run -d "$BUILDROOT_DIR" < "$patch_file" >/dev/null 2>&1; then
            patch -p1 -d "$BUILDROOT_DIR" < "$patch_file"
            echo "  -> Successfully applied"
        else
            echo "  -> Already applied or failed (skipping)"
        fi
    done
fi

echo "Buildroot patches applied successfully"
