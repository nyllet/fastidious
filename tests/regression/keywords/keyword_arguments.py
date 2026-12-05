"""A keyword argument is accepted when it names the position it already stands in

c++ has no keyword arguments, so `greet("world", loud=True)` can only be carried over by
passing the value positionally - which is right exactly when the keyword names the
parameter that is already in that position. `SemanticValidator` checks that against the
parameter names, which `FunctionDefNode` records on the function's symbol, and codegen
then writes only the value. **Dropping the name is safe precisely because it was
checked**: the check is what earns the right to discard it.

Out of position it is refused, with a message naming the parameter it collided with:
tests/negative/keywords/keyword_argument_out_of_position.py.

The values here are deliberately not bools. A bool prints as `1` in the generated c++
and `True` in python, which is a documented deviation
(tests/extensions/bool_prints_the_cpp_way.py) and would make this file an extension
rather than a regression test.
"""


def describe(name: str, count: int) -> None:
    """Say how many of something there are"""
    print(name)
    print(count)


def offset(start: int, step: int, label: str) -> None:
    """Print a couple of values with a label"""
    print(label)
    print(start + step)


def main() -> None:
    """Call them with the keywords in declaration order"""
    describe("apples", count=3)
    describe(name="pears", count=5)
    offset(1, step=2, label="sum")
    offset(start=10, step=20, label="another")


if __name__ == '__main__':
    main()
