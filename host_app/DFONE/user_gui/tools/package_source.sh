#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(cd "${script_dir}/.." && pwd)"
repo_dir="$(cd "${project_dir}/../../.." && pwd)"
dist_dir="${project_dir}/dist"
package_name="${PACKAGE_NAME:-DFONE_User_GUI_Source}"
package_root="${dist_dir}/${package_name}"
archive_path="${dist_dir}/${package_name}.tar.gz"

cmake -E rm -rf "${package_root}" "${archive_path}"
cmake -E make_directory "${package_root}/host_app"

rsync -a \
  --exclude 'build/' \
  --exclude 'build-*' \
  --exclude 'dist/' \
  --exclude '.git/' \
  --exclude '*.AppImage' \
  --exclude '*.exe' \
  --exclude '*.dll' \
  --exclude '*.so' \
  --exclude '*.a' \
  --exclude '*.o' \
  --exclude '*.cs16' \
  --exclude '*.xlsx' \
  --exclude 'dfone_calibration*.txt' \
  --exclude 'dfone_gain*.txt' \
  --exclude 'imgui.ini' \
  "${repo_dir}/host_app/DFONE" \
  "${package_root}/host_app/"

cmake -E make_directory "${package_root}/host_app/T510_AI_DPDK/gui/third_party"
rsync -a \
  --exclude '.git/' \
  --exclude 'examples/' \
  "${repo_dir}/host_app/T510_AI_DPDK/gui/third_party/imgui" \
  "${package_root}/host_app/T510_AI_DPDK/gui/third_party/"

cat > "${package_root}/BUILD_ON_UBUNTU.md" <<'EOF'
# Build DFONE User GUI on Ubuntu

This source package is intended to be built on the customer's machine, so the
resulting binary links against that machine's own glibc/libstdc++.

## Ubuntu 20.04 Dependencies

```bash
sudo apt update
sudo apt install -y cmake g++ pkg-config libglfw3-dev libglew-dev libgl1-mesa-dev
```

## Build

From the extracted package root:

```bash
cmake -S host_app/DFONE/user_gui -B host_app/DFONE/user_gui/build -DCMAKE_BUILD_TYPE=Release
cmake --build host_app/DFONE/user_gui/build --target dfone_user_gui -j"$(nproc)"
```

The GUI executable will be:

```text
host_app/DFONE/user_gui/build/dfone_user_gui
```

Run it with:

```bash
./host_app/DFONE/user_gui/build/dfone_user_gui
```

If the desktop has no OpenGL driver installed, install the vendor GPU driver or
Mesa OpenGL packages and try again.
EOF

(cd "${dist_dir}" && tar -czf "${archive_path##*/}" "${package_name}")

echo "Source package output:"
echo "${archive_path}"
