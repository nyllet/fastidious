"""A main function that needs no name guard to run

python only runs a module's main function if something calls it, which is why almost
every python program ends with the same two lines of ceremony:

    if __name__ == "__main__":
        main()

fastidious treats a function named main, taking no parameters and returning None, as
the entry point of the program - because that is what it becomes in c++, where main
is the entry point by definition. The boilerplate is not required, and this file does
not have it.

Run this under python and it prints nothing at all: main is defined and never called.
That is why the expected output is checked in beside this file rather than taken from
python3. The token streams are identical; it is the meaning that differs.

The guard is still accepted where it is wanted - every test under tests/regression
uses it, since those must print exactly what python prints.
"""

def greet(name: str) -> str:
    """Build a greeting"""
    return "hello " + name

def main() -> None:
    """Say hello without any name guard ceremony"""
    print(greet("world"))
    print("no boilerplate was required to run this")
