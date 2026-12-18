#!/usr/bin/env bash
# Build on Linux with NSIS 3 after "make PLATFORM=windows".
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
mkdir -p release

# Only remove the files we ship. Extra files, e.g. a teacher's exported
# JSON, and the separate application data directory must survive uninstall.
{
  echo '!macro RemoveAssets'
  while IFS= read -r path; do
    [[ $path =~ ^[a-zA-Z0-9./_-]+$ ]] || exit 1
    printf '  Delete "$INSTDIR\\%s"\n' "${path//\//\\}"
  done < <(find assets -type f | sort)
  while IFS= read -r path; do
    [[ $path =~ ^[a-zA-Z0-9./_-]+$ ]] || exit 1
    printf '  RMDir "$INSTDIR\\%s"\n' "${path//\//\\}"
  done < <(find assets -type d | sort -r)
  echo '!macroend'
  cat scripts/installer.nsi
} | LC_ALL=C.UTF-8 makensis -INPUTCHARSET UTF8 -V3 -
