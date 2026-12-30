#!/bin/sh
# Basic behavior tests; deliberately exercise only supported syntax.
set -eu
BIN="${1:-$(pwd)/minishell}"
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT HUP INT TERM
cd "$WORK"

run() {
    printf '%s\n' "$@" | "$BIN" 2>&1
}

run 'echo hello-minishell' 'exit' | grep -q 'hello-minishell'
run 'help' 'exit' | grep -q 'Built-in commands:'
run '' 'exit' | grep -q 'Goodbye!'
mkdir subdir
run 'cd subdir' 'pwd' 'exit' | grep -Fq "$WORK/subdir"
run 'echo redirected > output.txt' 'exit' >/dev/null
test "$(cat output.txt)" = redirected
run 'cat < output.txt' 'exit' | grep -q redirected
run 'echo pipeline | grep pipeline' 'exit' | grep -q pipeline
run 'sleep 0.1 &' 'exit' | grep -Eq 'Pid [0-9]+'
run 'minishell-command-not-found-12345' 'exit' | grep -q 'minishell-command-not-found-12345'
printf '%s\n' 'All smoke tests passed.'
