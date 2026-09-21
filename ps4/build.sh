#!/usr/bin/env bash
# Cross-build OpenGothic for the PlayStation 4 on orbsdk.
#
#   ps4/build.sh [--deploy] [--tag <text>]        (ORBSDK_ROOT: the orbsdk checkout, default beside this one)
#
# On the orbsdk branch the build is driven from orbsdk: tests/opengothic/build.sh configures this
# checkout with cmake/orbsdk.cmake, links Mesa from orbsdk's portlibs prefix and packages title
# TMPS10023 beside the ps4-support build's TMPS10021. Game data is not packaged; the title finds an
# installation at run time (ps4/og_ps4_boot.h).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ORBSDK_ROOT="${ORBSDK_ROOT:-$(cd "${ROOT}/.." && pwd)/orbsdk}"
[[ -x ${ORBSDK_ROOT}/tests/opengothic/build.sh ]] || { echo "!! no orbsdk at ${ORBSDK_ROOT}; set ORBSDK_ROOT" >&2; exit 2; }
export OPENGOTHIC_DIR="${ROOT}"
exec "${ORBSDK_ROOT}/tests/opengothic/build.sh" "$@"
