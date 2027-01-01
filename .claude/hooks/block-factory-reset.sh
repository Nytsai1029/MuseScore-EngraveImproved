#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
#
# Blocks runs of the app with -F / -R. On macOS these wipe the real preferences, whatever HOME is set to.

set -euo pipefail

command="$(python3 -c 'import json, sys; print(json.load(sys.stdin).get("tool_input", {}).get("command", ""))')"

# One simple command per line. Line continuations are joined first.
segments="$(printf '%s' "${command}" | perl -0pe 's/\\\n/ /g; s/[;&|()`]+/\n/g')"

# The app is a path that ends in mscore, or a plain "mscore" at the start of the command.
# Short options can be combined, as in -fF.
if printf '%s\n' "${segments}" | grep -qE \
    '(/mscore["'\'']?|^[[:space:]]*mscore)[[:space:]](.*[[:space:]])?["'\'']?(-[A-Za-z]*[FR][A-Za-z]*|--factory-settings|--revert-settings)["'\'']?([[:space:]]|$)'; then
    printf '%s\n' "Blocked: -F and -R wipe the real preferences of the app, also with another HOME. Run it without them." >&2
    exit 2
fi
