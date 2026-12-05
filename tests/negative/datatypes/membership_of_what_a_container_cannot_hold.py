"""Asking whether a container holds something it could never hold.

python answers these - False, every time, because nothing in a list of ints is ever
equal to a str - and mypy refuses them, calling it a non-overlapping container check.
So the question is one nobody meant to ask, and the c++ is worse than useless:
std::ranges::contains compares each element against the value, which does not compile
at all when the two are a str and an int.

The str case is its own sentence. 'in' over a str asks about a substring rather than
a character, python having no character type, so the left side has to be a str - and
python raises TypeError there rather than answering False.

All four are reported at once, the rule living in one pass.
"""


def main() -> None:
    """Ask four questions whose answer is already known."""
    numbers: list[int] = [5, 2, 3]
    print("planet" in numbers)

    words: list[str] = ["alpha", "beta"]
    print(3 in words)

    ages: dict[str, int] = {"zebra": 5}
    print(3 in ages)

    greeting: str = "hello world"
    print(3 in greeting)
