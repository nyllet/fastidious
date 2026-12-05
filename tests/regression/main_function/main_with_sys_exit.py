"""Verify return codes from main

The exit code is part of what the generated program has to reproduce, so both
tools/pre-commit.sh and tools/status.sh compare it against python's rather than
requiring it to be zero.

The condition deliberately depends on the command line. A constant one
(success = False) would make cppcheck object to the generated c++ - correctly, since
the branch really is dead - and it would also stop this file from testing that
sys.argv reaches main() as argc.
"""

import sys

def main() -> None:
    """Return 0 or 1 depending on success"""
    success = len(sys.argv) == 99  # no run has 98 arguments, so this fails

    if success:
        sys.exit(0)  # Exit with return code 0 (success)
    else:
        sys.exit(1)  # Exit with return code 1 (failure)

if __name__ == "__main__":
    main()
