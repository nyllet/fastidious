"""An element assigned into a container that cannot hold it

A subscripted target sets an *element*, so the value has to fit what the container holds
and the index has to fit what it is indexed by - the container's parameters rather than
the container itself.

**mypy rejects all seven shapes below**, so none of this is fastidious being stricter
than its linters. python raises `TypeError` for the last four. The first three it runs,
quietly putting a str into a dict that was declared to hold int - which is why they are
the dangerous ones: nothing says a word until the c++ compiler does.

All seven are reported together, every one of them coming from TypeInferenceVisitor.
The container's type has to be known before any of this can be asked, which is what puts
the rule in that pass rather than in SemanticValidator.

**Each container is read after being assigned into**, and it has to be: an unread local
is refused by SemanticValidator, which runs first, and `main` stops after a pass
reports - so without the reads this file would be refused for a reason that has nothing
to do with what it is named after.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Assign an element into each kind of container, then read it back"""
    scores: dict[str, int] = {"a": 1}
    scores["b"] = "text"
    scores[5] = 2
    print(len(scores))
    values: list[int] = [1, 2]
    values[0] = "text"
    values["a"] = 3
    print(len(values))
    text = "one"
    text[0] = "x"
    print(text)
    pair: tuple[int, str] = (1, "a")
    pair[0] = 2
    print(pair)
    seen: set[int] = {1}
    seen[0] = 2
    print(len(seen))


if __name__ == '__main__':
    main()
