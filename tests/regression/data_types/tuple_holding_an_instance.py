"""A tuple that holds an object of a class

A tuple keeps a type per position, so the generated c++ has to spell every one of them:
`std::tuple<Dog, int>`. **Nothing in the ir can work out that `Dog('rex')` is a Dog** -
a lowered callee is a bare name, and only a pass with a symbol table can look the class
up - so the answer is carried onto the lowered call where it is still known.

Without that the literal's own type came out `auto`, and the generated line read

    std::tuple<Dog, int> pair = auto{Dog("rex"), 1};   too many initializers for 'auto'

which is accepted python that does not compile. The declared and the inferred spelling
went the same way, the type of the literal being the thing at fault rather than the
annotation.

**Printing is what checks it**, because a test that only transpiled would not notice:
the position holding the object is read back through a method, so the element has to
really be a Dog and not something the compiler guessed.
"""


class Dog:
    """Hold a name"""

    def __init__(self, name: str) -> None:
        self.name = name

    def speak(self) -> str:
        """Answer the name"""
        return self.name


def main() -> None:
    """Hold one in a tuple, declared and inferred, and read both back"""
    declared: tuple[Dog, int] = (Dog('rex'), 1)
    inferred = (Dog('fido'), 2)
    print(declared[0].speak())
    print(declared[1])
    print(inferred[0].speak())
    print(inferred[1])


if __name__ == '__main__':
    main()
