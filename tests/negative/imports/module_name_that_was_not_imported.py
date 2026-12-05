"""A stdlib module's name means nothing until the module is imported

'import random' binds the name and declares no symbol, so the only record that 'random'
stands for anything is the import itself. Without one the name is as undeclared as any
other, and fastidious has to say so: left alone it reaches the generated c++ verbatim,
where random() is C's own from <cstdlib> and the call becomes 'too many arguments to
function long int random()'.

Both linters agree, which puts this at the floor rather than above it: pylint reports
E0602 undefined-variable and scores the file 0.00/10, and mypy rejects it too.
"""


def main() -> None:
    """Call a module that nothing imported"""
    print(random('a'))


if __name__ == '__main__':
    main()
