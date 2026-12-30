# lumesql - A minimal SQL database engine in C
# Copyright (C) 2026 - 2027 Yixiang Qiu. All rights reserved.
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Test helpers for sh, with the output style of utest. Source it, then:
#
#   suite "name"
#   check "case" "$actual" "$expected"
#   end_suite
#   summary                             # last: its status is the result
#
# verbose=1 lists every case. Otherwise only suites and failed cases are shown.

verbose=0
cases=0
cases_failed=0
suites=0
suites_failed=0

# Like utest: color only on a terminal and without NO_COLOR.
if [ -t 1 ] && [ -z "${NO_COLOR+set}" ]; then
    green=$(printf '\033[32m')
    red=$(printf '\033[31m')
    cyan=$(printf '\033[36m')
    reset=$(printf '\033[0m')
else
    green='' red='' cyan='' reset=''
fi

running() { printf '%s\n' "[${cyan}RUNNING${reset}] $1"; }
passed() { printf '%s\n' "$1[${green}PASSED ${reset}] $2"; }
failed() { printf '%s\n' "$1[${red}FAILED ${reset}] $2"; }

suite() {
    suite_name=$1
    failed_before=$cases_failed
    suites=$((suites + 1))
    [ "$verbose" -eq 0 ] || running "TEST SUITE: $suite_name"
}

end_suite() {
    if [ "$cases_failed" -eq "$failed_before" ]; then
        passed "" "TEST SUITE: $suite_name"
    else
        suites_failed=$((suites_failed + 1))
        failed "" "TEST SUITE: $suite_name"
    fi
}

check() {
    cases=$((cases + 1))
    if [ "$2" = "$3" ]; then
        [ "$verbose" -eq 0 ] || passed " |- " "TEST CASE: $1"
    else
        cases_failed=$((cases_failed + 1))
        failed " |- " "TEST CASE: $1"
        printf '%s\n' "$3" | sed 's/^/   |  expect: /'
        printf '%s\n' "$2" | sed 's/^/   |  actual: /'
    fi
}

summary() {
    echo
    echo "[CASES ] failed: $cases_failed/$cases, passed: $((cases - cases_failed))/$cases"
    echo "[SUITES] failed: $suites_failed/$suites, passed: $((suites - suites_failed))/$suites"
    [ "$cases_failed" -eq 0 ]
}
