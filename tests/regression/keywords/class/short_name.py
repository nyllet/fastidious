"""Verify that a short class name is accepted

The object is given a name because a constructor call on a line of its own is
refused - c++ would destroy such an object where it is made - and the name is then
read, because one nothing reads is refused too. Both rules are about the generated
c++, where the first leaves an object built and dropped and the second a local nothing
uses, and the main guard's statements are main()'s body there like any other.

So the method exists to be called: it is what reads `instance`, and it uses `self`,
which a method here has to.
"""

class _:
    """very short name"""

    def __init__(self) -> None:
        self.greeting = "hello from the method"
        print("hello from the ctor")

    def greet(self) -> None:
        """Say the greeting the constructor kept"""
        print(self.greeting)

if __name__ == '__main__':
    instance = _()
    instance.greet()
