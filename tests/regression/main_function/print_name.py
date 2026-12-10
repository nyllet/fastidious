"""Verify that __name__ is defined

In the file being run, python's `__name__` is `"__main__"`. fastidious knows which file
that is while it transpiles, so it writes the name itself where `__name__` stood, and
the two literals join into one.

tests/regression/main_function/module_name/ has an imported module's name as well.
"""

if __name__ == '__main__':
    print("my name is " + __name__)
