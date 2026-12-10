"""A module-level function named after one in the C library

`<cstdio>` may declare `remove(const char*)` at global scope, and a string literal
matches that exactly where this function needs a conversion - so `remove('a label')`
would call the C library and try to delete a file. Every ISO C library function name is
refused for a module-level function.
"""


def remove(label: str) -> None:
    """Say what was dropped"""
    print('dropped ' + label)


def main() -> None:
    """Call it with a literal, and again through a name"""
    remove('a label')
    held = 'another label'
    remove(held)


if __name__ == '__main__':
    main()
