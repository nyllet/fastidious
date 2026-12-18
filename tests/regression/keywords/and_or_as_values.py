"""'and' and 'or' answering one of their operands

python's `or` answers the first operand that is true, or the last; `and` the first that
is false, or the last. Used as a value, each becomes a c++ conditional expression whose
condition is the test an `if` would make:

    name or "stranger"        !name.empty() ? name : "stranger"
    count and other           count ? other : count
    a or b or "anon"          !a.empty() ? a : !b.empty() ? b : "anon"
    a and b and c             a ? (b ? c : b) : a
    text or "nothing"         the value text holds, where it holds a true one

A chain is one conditional per operand whichever way it was bracketed, and an optional
on the left of an `or` answers what it holds. Every operand but the last is read twice,
which is why each of those is a name here - a call there is refused.
"""

PUNCTUATION = "!"


class Person:
    """Someone who may or may not have a nickname"""

    def __init__(self, nickname: str) -> None:
        """Remember the nickname, which may be empty"""
        self.nickname = nickname

    def called(self, name: str) -> str:
        """Answer the nickname, then the name, then a stand-in"""
        return self.nickname or name or "anon"


def pick(name: str, count: int, other: int, text: str | None) -> None:
    """Answer one operand of each shape"""
    print(name or "stranger")
    print(count or 42)
    print(count and other)
    print(text or "nothing")
    print((name or "x") + PUNCTUATION)
    print(-(count or other))
    first = name and PUNCTUATION
    print(first)
    print(count and other and count)


def main() -> None:
    """Try false operands, then true ones"""
    pick("", 0, 5, None)
    pick("", 0, 5, "")
    pick("bob", 3, 0, "words")
    print(Person("").called(""))
    print(Person("").called("robert"))
    print(Person("bob").called("robert"))


if __name__ == '__main__':
    main()
