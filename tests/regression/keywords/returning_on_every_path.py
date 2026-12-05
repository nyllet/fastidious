"""A 'while True' is a path that returns, whether or not it holds a break

A function declared to answer something is refused when a path through it can reach the
end without returning - `tests/negative/functions/no_return_on_every_path.py` is that
refusal. This is the accepting side of the same rule, and mypy accepts both functions
here too.

`first_match` leaves its loop only by returning, so nothing follows the loop and
nothing needs to: control cannot reach the end of the function at all. `counted` is
written the same way as far as the condition is concerned, and is a different case
entirely, because the break lets control out - so the `return` below the loop is what
makes it whole. Telling the two apart means looking inside the loop for a break rather
than reading the condition alone, and a break nested in an `if` still counts, which is
how `counted` is written.

Either function would have to be refused if that distinction were lost, so a regression
here is a refusal rather than wrong output.
"""


def first_match(limit: int) -> int:
    """Walk until the answer turns up, leaving the loop only by returning"""
    value = 0
    while True:
        if value == limit:
            return value
        value = value + 1


def counted(limit: int) -> int:
    """Leave the loop by breaking, and answer below it"""
    total = 0
    while True:
        total = total + 1
        if total == limit:
            break
    return total


def main() -> None:
    """Ask both"""
    print(first_match(2))
    print(counted(4))


if __name__ == '__main__':
    main()
