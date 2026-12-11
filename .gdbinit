# GDB settings for debugging Criterion tests.
#
# Criterion runs every test in a child process (via BoxFort), so a plain
# `gdb ./build/debug/tests/test_x` never stops at breakpoints inside a test.
# These settings make GDB follow the child, and let BoxFort's own SIGSTOP and
# SIGCONT pass through so the parent/child handshake still works.
#
# Only the FIRST test that runs is followed: always pass a filter, e.g.
#   gdb -x .gdbinit --args ./build/debug/tests/test_utils -j1 \
#       --filter='index_from_zero/negative_index_valid'
# Or via just:
#   just gdb-test -f 'index_from_zero/negative_index_valid' test_utils
#
# Harmless for programs that do not fork, such as build/*/bin/demo.

set follow-fork-mode child
set detach-on-fork on
handle SIGSTOP nostop noprint pass
handle SIGCONT nostop noprint pass
set print pretty on
