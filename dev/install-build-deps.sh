#!/usr/bin/env bash
# <summary>
# Installs the packages needed to build Draggables on Ubuntu or Kubuntu.
#   sudo bash dev/install-build-deps.sh
# </summary>
# <remarks>
# The one root step in the project (PLAN.md section 8). It only runs
# apt-get install on the fixed list below and is safe to repeat. It installs
# nothing that upgrades the running desktop's Plasma libraries. Nothing
# here needs plasma-workspace-dev, which would do exactly that.
# libkf6statusnotifieritem-dev (added 30/11/2026, PLAN.md section 13,
# phase 15) is the build half of the tray entry's library; its runtime is
# already part of Plasma and the two come at the same version.
# </remarks>
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
    echo "Run this with sudo: sudo bash \"$0\"" >&2
    exit 1
fi

packages=(
    cmake
    ninja-build
    extra-cmake-modules
    qt6-declarative-dev
    qt6-wayland-dev
    liblayershellqtinterface-dev
    qml6-module-qttest
    qml6-module-org-kde-layershell
    libkf6statusnotifieritem-dev
)

apt-get update || echo "WARNING: apt-get update reported errors (see above). Carrying on with the lists that did refresh." >&2
apt-get install -y --no-install-recommends "${packages[@]}"

echo
echo "Build dependencies installed:"
for p in "${packages[@]}"; do
    printf '  %-36s %s\n' "$p" "$(dpkg-query -W -f='${Version}' "$p" 2>/dev/null || echo MISSING)"
done
