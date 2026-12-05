"""A variable cannot be assigned from a function that returns nothing

**mypy and pylint both refuse it** - `func-returns-value` and `E1111
assignment-from-no-return`, which scores the file 0.00/10 - so this is not one of the
places fastidious is stricter than its linters.

It is knowable at all because a function's return type is recorded on its symbol in the
enclosing scope, which is also what lets `x = f()` be declared with a real type rather
than `auto`.
"""

def do_something() -> None:
    """print something then return nothing"""
    print("Doing something...")

if __name__ == '__main__':
    result = do_something()
