"""Verify that '@staticmethod' on a function that is not a method is refused

What the decorator says is that this def takes no instance, which is only worth saying
where a def otherwise would - and outside a class body none does. c++ has the word
`static` at namespace scope too, and it means something else entirely there: the name
is kept out of every other translation unit, which is nothing the author asked for.

**python runs this**, staticmethod objects having been callable since 3.10, and pylint
scores it 10.00/10. **mypy refuses it**, as `"staticmethod" used with a non-method`,
which is where the message's own wording comes from.
"""


@staticmethod
def greet(name: str) -> None:
    """Say hello"""
    print("hello " + name + "!")


def main() -> None:
    """Call the decorated function"""
    greet("world")


if __name__ == '__main__':
    main()
