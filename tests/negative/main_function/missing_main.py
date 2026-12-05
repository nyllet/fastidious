"""Verify that a bare script is rejected

A module holds declarations - imports, assignments, functions, classes and the main
guard - so a statement that runs has to be inside a function. A script that calls
`print` at module level and declares nothing is refused on that line.

A module with no main at all is accepted, which is what an imported module looks like,
so the rule is about the statement rather than about the absence of a main.

**python and both linters are content**: the file prints hello world and exits 0,
pylint scores it 10.00/10 and `mypy --strict` finds nothing. The argument is the c++
one - a statement at namespace scope is not something c++ has.

The expected diagnostic is checked in beside this file.
"""

print("hello world")
