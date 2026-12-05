"""A str class attribute used where c++ stores one

A class attribute is written out in the generated header, where a `std::string`
cannot be `constexpr` - so a str one is a `std::string_view`, the same spelling a
module constant gets and for the same reason. A view owns nothing, and the
constructor that builds a `std::string` from one is explicit, so each position that
keeps the characters has to say so while each position that only reads them does not.

**An attribute built from another attribute is the shape that cannot be written any
other way**: `copy = label` is a declaration in the generated class body, so there is
nowhere else to put the conversion.

Written with string literals every line here would compile with none of the
conversions in place, a literal converting on its own exactly where a view does not -
so the generated header is the only thing that can show them, and nothing below can
be checked by reading what the program prints.
"""


class Tin:
    """A tin that knows what it is called"""

    label = "capped"
    copy = label

    def returned(self) -> str:
        """Answer the attribute, where the signature declares a str"""
        return self.label

    def copied(self) -> str:
        """Answer the attribute that was built from the other one"""
        return self.copy

    def held(self) -> str:
        """Keep it in a local, which may then be given another value"""
        local = self.label
        local = local + "!"
        return local

    def joined(self) -> str:
        """Add to it, where a view has no operator+ of its own"""
        return self.label + "-" + self.copy

    def placed(self) -> str:
        """Place it, which concatenates unless a spec sends it through std::format"""
        return f"{self.label}/{self.label:>8}"

    def listed(self) -> None:
        """Hold it in a list, which owns what it holds"""
        words = [self.label, "other"]
        print(words)


def main() -> None:
    """Read the attribute every way a str may be read"""
    tin = Tin()
    print(tin.returned())
    print(tin.copied())
    print(tin.held())
    print(tin.joined())
    print(tin.placed())
    tin.listed()


if __name__ == '__main__':
    main()
