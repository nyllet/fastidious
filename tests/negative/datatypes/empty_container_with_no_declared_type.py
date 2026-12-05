"""An empty container where nothing says what it would hold

**python accepts all four.** Accepting them here would be the worst of the three ways
to fail - not a refusal, not a build error, but a different program:

    print(set())      python: set()      would print: 0
    print([])         python: []         would print: 0
    print({})         python: {}         would print: 0
    print(f"{set()}") python: set()      would print: 0

No error, no warning from the c++ compiler, just a different program. The cause is one
decision meeting another: codegen writes an empty container as a bare `{}` so that a
declaration can supply the element type, and a braced-init-list binds to the `bool`
overload of `fastidious::to_string`. That overload refuses `{}` outright, so the slip
fails to compile - but the real fix is here, refusing the program that produces it.

**The empty tuple `()` was never affected**, its codegen spelling `std::tuple<>` rather
than `{}`.

python can leave the type open because a value carries its own as the program runs.
c++ has to spell the container out, and there is no answer to "a vector of what" here.
Declaring it supplies one, and that still works -
`tests/regression/data_types/sets.py` and `dicts` do exactly that:

    seen: set[int] = set()
    values: list[int] = []
    scores: dict[str, int] = {}

**An assignment with no annotation is the same rule.** `x = []` gives the generated
declaration no more to go on than `print([])` gives the call, so it is refused here too,
and the message names the shape that works - the fix is to annotate, not to move the
value somewhere else.

mypy accepts the four printed lines (it infers `list[Unknown]` and friends), so this is
a place fastidious is deliberately stricter - it has to be, since the generated c++
cannot be written at all without the element type. mypy does reject the bare
assignments, with `var-annotated`: "Need type annotation".
"""


def main() -> None:
    """Write each empty container where nothing can give it a type"""
    print(set())
    print([])
    print({})
    print(f"{set()}")
    bare_list = []
    bare_set = set()
    bare_dict = {}
    print(len(bare_list) + len(bare_set) + len(bare_dict))


if __name__ == '__main__':
    main()
