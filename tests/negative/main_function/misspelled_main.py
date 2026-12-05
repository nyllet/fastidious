"""Verify that a misspelled main guard is rejected

A module holds declarations, and the one `if` that belongs among them is the main
guard. Anything else lands at namespace scope in the generated c++, where there are no
statements at all, so a guard spelled `__mian__` does not compile.

**python and both linters are content with it**: the file runs, prints nothing and
exits 0, pylint scores it 10.00/10 and `mypy --strict` finds nothing. A guard that can
never fire is a program that does nothing, which is the defect rather than a defence,
so this is one of the places fastidious is deliberately stricter.

The rule is about the `if` rather than about the spelling - `if LIMIT == 1:` at module
level is refused by the same message.

The expected diagnostic is checked in beside this file.
"""

if __name__ == '__mian__':
    print("hello")
