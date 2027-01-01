#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
#
# Builds one unit test suite, runs it in parallel from a scratch folder, and compares the failing tests with a list.

set -euo pipefail

readonly HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly ROOT="$(cd "${HERE}/../../../.." && pwd)"
readonly BUILD_DIR="${BUILD_DIR:-${ROOT}/build.debug}"
readonly SHARDS="${SHARDS:-6}"
readonly TIMEOUT="${TIMEOUT:-120}"

function usage() {
    printf '%s\n' \
        "Usage: ${0} <target> [--filter <gtest filter>] [--compare <file>] [--no-build]" \
        "" \
        "  --compare <file>  list of tests that fail without your change, one name per line" \
        "                    [known-failures/<target>.txt next to this skill, if it exists]" \
        "" \
        "Environment: BUILD_DIR, SHARDS [${SHARDS}], TIMEOUT in seconds per shard [${TIMEOUT}], OUT (folder for the results)"
}

function main() {
    if [[ "$#" -lt 1 || "${1}" == "-h" || "${1}" == "--help" ]]; then
        usage
        exit 1
    fi

    local -r target="${1}"
    shift

    local filter="*" build=1
    local compare="${HERE}/../known-failures/${target}.txt"
    while [[ "$#" -gt 0 ]]; do
        case "${1}" in
            --filter) filter="${2}"; shift ;;
            --compare) compare="${2}"; shift ;;
            --no-build) build=0 ;;
            *) usage; exit 1 ;;
        esac
        shift
    done

    if [[ "${build}" == "1" ]]; then
        while pgrep -x ninja > /dev/null; do
            printf 'Waiting for another build to finish\n'
            sleep 5
        done
        ninja -C "${BUILD_DIR}" "${target}" | tail -n 3
    fi

    local -r binary="$(find "${BUILD_DIR}/src" -type f -name "${target}" -perm -111 | head -n 1)"
    if [[ -z "${binary}" ]]; then
        printf 'No program %s in %s\n' "${target}" "${BUILD_DIR}" >&2
        exit 1
    fi

    # The tests write the scores they compare into the current folder
    local -r out="${OUT:-$(mktemp -d "${TMPDIR:-/tmp}/${target}.XXXXXX")}"
    mkdir -p "${out}/home"
    export HOME="${out}/home" QT_QPA_PLATFORM=offscreen

    if ! grep -qa GTEST_TOTAL_SHARDS "${binary}"; then
        local qt_code=0
        (cd "${out}" && "${binary}" > "${out}/output.log" 2>&1) || qt_code=$?
        printf '%s is a Qt Test program, run without shards, filter, and comparison. Exit code: %s\nResults: %s\n' \
            "${target}" "${qt_code}" "${out}"
        exit "${qt_code}"
    fi

    local i pids=()
    for ((i = 0; i < SHARDS; ++i)); do
        mkdir -p "${out}/shard-${i}"
        (
            cd "${out}/shard-${i}"
            # macOS has no timeout command
            GTEST_TOTAL_SHARDS="${SHARDS}" GTEST_SHARD_INDEX="${i}" \
                exec perl -e 'alarm shift; exec @ARGV' "${TIMEOUT}" "${binary}" --gtest_filter="${filter}" \
                > "${out}/shard-${i}.log" 2>&1
        ) &
        pids+=("$!")
    done

    local code crashed=0
    for ((i = 0; i < SHARDS; ++i)); do
        code=0
        wait "${pids[i]}" || code=$?
        # Google Test ends with 0 or 1, after a summary
        if [[ "${code}" -gt 1 ]] || ! grep -q '^\[==========\] .* ran\.' "${out}/shard-${i}.log"; then
            crashed=1
            printf 'CRASHED or timed out (exit code %s), last test: %s\n' "${code}" \
                "$(grep '^\[ RUN' "${out}/shard-${i}.log" | tail -n 1 | sed 's/^\[ RUN *\] //')"
        fi
    done

    cat "${out}"/shard-*.log | grep -oE '^\[  FAILED  \] [^ ,]+\.[^ ,]+' | sed 's/^\[  FAILED  \] //' | sort -u \
        > "${out}/failed.txt" || true

    local -r run="$(cat "${out}"/shard-*.log | grep -c '^\[ RUN' || true)"
    local -r failed="$(wc -l < "${out}/failed.txt" | tr -d ' ')"
    printf '%s tests run, %s failed\nResults: %s\n' "${run}" "${failed}" "${out}"
    if [[ "${run}" == "0" && "${crashed}" == "0" ]]; then
        printf 'No test matches the filter\n' >&2
        exit 1
    fi

    local new="${out}/failed.txt"
    if [[ -f "${compare}" ]]; then
        new="${out}/failed-new.txt"
        sort -u "${compare}" | comm -13 - "${out}/failed.txt" > "${new}"
        printf '%s of them are not in %s\n' "$(wc -l < "${new}" | tr -d ' ')" "$(basename "${compare}")"
        if [[ "${filter}" == "*" && "${crashed}" == "0" ]]; then
            sort -u "${compare}" | comm -23 - "${out}/failed.txt" | sed 's/^/No longer fails: /'
        fi
    fi
    sed 's/^/FAILED: /' "${new}"

    [[ "${crashed}" == "0" && ! -s "${new}" ]]
}

main "$@"
