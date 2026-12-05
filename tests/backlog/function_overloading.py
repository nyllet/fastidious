"""Demonstrate that fastidious has function overloading in a way that python has not

NOT SUPPORTED YET. fastidious rejects this with

    Failed to insert 'print_me' into the symbol table: it already exists

because SymbolTable::insert() allows one symbol per name in a scope. Overloading
needs a name to carry several declarations and a call to pick between them by
argument type.

It belongs in tests/extensions once it works - python cannot express it, so it can
never pass mypy (no-redef) and python cannot run it either: the second def shadows
the first, so print_me(1) raises TypeError. That is why tests/extensions takes its
expected output from a checked-in .expected file rather than from python3.
"""

def print_me(a: int) -> None:
    """print an integer"""
    print("int: " + str(a))

def print_me(a: str) -> None:
    """print a string"""
    print("str: " + a)

if __name__ == "__main__":
    print_me(1)
    print_me("1")
