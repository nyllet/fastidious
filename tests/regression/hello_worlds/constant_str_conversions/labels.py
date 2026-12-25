"""A str constant used everywhere c++ stores one

A module level constant is written into this module's header, and a `std::string`
cannot be `constexpr` there - so a str constant is spelled `std::string_view`, which
is a different **type** rather than a different constness. A view owns nothing, and
the constructor that builds a `std::string` out of one is explicit.

So a position that *stores* the characters has to say so, while one that only reads
them takes the view as it stands. Both kinds are below, because getting the second
kind wrong costs a needless copy of every constant in the program.

**Written with string literals this file would pass with none of the conversions in
place**: a literal is a `const char[]` and converts on its own in exactly the positions
a view does not. Every line below reads the constant instead.

The conversions cannot be seen by running the program - `capped` reads the same
however it was stored - so `main.expected-cpp` is what shows them.
"""

LABEL = "capped"
COPY = LABEL


def echoed(what: str) -> str:
    """Answer what it was handed, through a parameter declared str"""
    return what


def returned() -> str:
    """Answer the constant, where the signature declares a str"""
    return LABEL


def copied() -> str:
    """Answer the constant that was built from the other one"""
    return COPY


def held() -> str:
    """Keep it in a local, which is a std::string and may be given another value"""
    local = LABEL
    local = local + "!"
    return local


def joined() -> str:
    """Add to it, where a view has no operator+ of its own"""
    return LABEL + "-" + COPY


def placed() -> str:
    """Place it twice: a bare placeholder is concatenated, one with a spec is not"""
    return f"{LABEL}/{LABEL:>8}"


def passed_on() -> str:
    """Hand it to a parameter declared str, which binds a const std::string&"""
    return echoed(LABEL)


class Tag:
    """Something holding a str, which its constructor and a method are handed"""

    def __init__(self, text: str) -> None:
        """Keep the text"""
        self.text = text

    def shown(self) -> str:
        """Answer the text"""
        return self.text

    def relabelled(self, text: str) -> str:
        """Answer the text, and the one it would be given instead"""
        return self.text + " to " + text


def constructed() -> str:
    """Hand it to a constructor, in a declaration and in an expression, and to a
    method, each of which binds a const std::string&"""
    tag = Tag(LABEL)
    return Tag(LABEL).shown() + " " + tag.relabelled(LABEL)


def stored() -> None:
    """Hold it in each container, every one of which owns what it holds"""
    words = [LABEL, "other"]
    table = {LABEL: "value"}
    seen = {LABEL}
    print(words)
    print(table)
    print(sorted(seen))


def gathered() -> set[str]:
    """Answer a set holding the constant, built where the caller cannot see it"""
    return {LABEL, "other"}


def looked_up() -> str:
    """Ask a set for it, which looks a key up by the type it stores and has no
    heterogeneous lookup to fall back on"""
    seen = gathered()
    if LABEL in seen:
        return "found"
    return "missing"


def keyed() -> None:
    """Read a dict entry by it, which asks a dict for a key of the type it stores"""
    table = {LABEL: "value"}
    print(table[LABEL])


def asked() -> str:
    """Ask a str method of it, which answers a new str rather than a view of one"""
    return LABEL.strip()


def only_read() -> None:
    """Read it without storing it, so it stays the view it was declared as"""
    print(LABEL)
    print(len(LABEL))
