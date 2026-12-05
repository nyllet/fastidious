"""A program may declare a remove of its own

`os.remove` is recognised by where the name came from rather than by how it is spelled:
`from os import remove` records `os` on the symbol it declares, and the lowering asks
the symbol. A rule written on the spelling alone would rewrite the function below into
a call on the runtime header instead - which would not fail to compile, it would delete
a file the program never asked about.

**What this catches**: the text printed here is the function's own. A lowering that
claimed the name would generate `fastidious::remove(label)`, and the first call is
given a path that is not there, so such a lowering would raise rather than quietly
delete something - the test fails either way, and fails safely.

The argument is held in a name rather than written as a literal on purpose. c++
declares a `remove(const char*)` of its own in `<cstdio>`, and a string literal
matches that exactly where reaching this function needs a conversion - so a literal
would call the C library here whatever fastidious generated. That is a defect of its
own and has a file: tests/backlog/negative/a_name_the_c_library_answers_to.py.

The module form needs no such care - `import os` declares nothing at all, the name
standing for the module itself - so `os.remove` is recognised by its spelling, which
is what tests/regression/files/removing_a_file.py writes.
"""


def remove(label: str) -> None:
    """Take an item off the list, which is only ever a thing to say"""
    print('dropped ' + label)


def main() -> None:
    """Call the program's own remove rather than the one in os"""
    absent = '/tmp/fastidious_a_path_that_does_not_exist'
    remove(absent)
    second = 'the second item'
    remove(second)


if __name__ == '__main__':
    main()
