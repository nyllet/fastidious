"""Rejected: two leading underscores on a local variable

A local is already private to its function, so there is nothing for the underscores to
ask for. python does not mangle them here either - mangling happens only in a class
body - so the name would reach the generated code as written.
"""
def main() -> None:
    """count privately"""
    __count = 3
    print(__count)

if __name__ == '__main__':
    main()
