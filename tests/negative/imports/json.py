"""A module named after one in the standard library

**python accepts this** - and that is the problem. A file called `json.py` shadows the
standard library's `json` for anything that imports it with this directory on the path,
which is a confusing failure a long way from its cause.

fastidious refuses it by its **filename**, before reading a line of it:

    Illegal module name: 'json'. Redefinition of stdlib modules not permitted.

The check is on the name of the file rather than on anything inside, which is why this
file's contents are unremarkable. What fastidious counts as a stdlib module comes from
the build machine's `stdlib_list` package, so the set follows the python that cmake
found - see cmake/generate_builtins.py.

**The rule shapes the suite elsewhere**: four of the negative tests in
tests/negative/misused_cpp_keywords/ are named `<keyword>_as_a_name.py` rather than
`<keyword>.py`, because enum, operator, struct and this are stdlib module names as well
as c++ keywords. Named plainly they would be rejected for their filename rather than
for the keyword they were written to document - a test passing for the wrong reason.
"""


def main() -> None:
    """Do something unremarkable"""
    print("the name of this file is the whole problem")


if __name__ == '__main__':
    main()
