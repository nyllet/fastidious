"""Rejected: two leading underscores on a local variable

A local is already private to its function, so there is nothing for the underscores to
ask for. python does not mangle them here either - mangling happens only in a class
body - so the name would reach the generated code as written. Where dropping the
underscores leaves no name, as with '__2', none is suggested.
"""
def main() -> None:
    """count privately"""
    __count = 3
    __2 = 2
    print(__count, __2)

if __name__ == '__main__':
    main()
