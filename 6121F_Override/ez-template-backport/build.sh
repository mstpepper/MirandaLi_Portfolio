#!/usr/bin/env bash
# Rebuilds firmware/EZ-Template.a and the two patched headers from EZ-Template v3.2.2 plus the patches in this folder.
# Needs git, make, perl and the PROS toolchain (arm-none-eabi-g++) on the PATH.  On Windows, run it from Git Bash.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
project="$(dirname "$here")"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

git clone --quiet --depth 1 --branch v3.2.2 https://github.com/EZ-Robotics/EZ-Template.git "$work/ez"
cd "$work/ez"
git -c user.name=backport -c user.email=backport@localhost -c advice.detachedHead=false am --quiet "$here"/patches/*.patch
make library -j4

cp bin/EZ-Template.a "$project/firmware/EZ-Template.a"
# The project keeps EZ-Template's headers with Windows line endings
for header in PID.hpp drive/drive.hpp; do
  perl -pe 's/\r?\n/\r\n/' "include/EZ-Template/$header" > "$project/include/EZ-Template/$header"
done

echo "Installed the patched EZ-Template.a, PID.hpp and drive/drive.hpp into $project"
