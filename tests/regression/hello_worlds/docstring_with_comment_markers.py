"""A docstring may contain the characters that open and close a c++ comment

A docstring is prose and may say anything, which includes talking about c++: a pointer
is written `int *p`, and a block comment is /* like this */. Every docstring becomes a
doxygen `/** ... */` block in the generated source, so those two characters next to
each other are the one thing that cannot be copied across untouched.

`*/` is the dangerous half. It closes the comment early, and the rest of the sentence
lands in the source as code - which is why a stray backtick, or a word reported as not
naming a type, is what this looks like from the c++ compiler rather than anything
about comments. `/*` only warns, under -Werror=comment, and is parted for the same
reason. A space between the two reads the same and cannot do either.

A function docstring goes through the same writer, so `greet` carries the markers too
and proves it is the writer rather than the module header that handles them.
"""

def greet(name: str) -> str:
    """Say hello /* without */ ending the comment this becomes"""
    return 'hello ' + name


def main() -> None:
    """Greet the world"""
    print(greet('world'))


if __name__ == '__main__':
    main()
