"""An imported constant used where its type has to be known

A name is inserted into the symbol table as the `from` line is parsed, which is before
the module it comes from has been read - so until the modules are ordered by what
imports what, the name has no type here at all. Everything below needs one.

**A container is what makes this visible.** `[LABEL]` is spelled from its element type,
so without one it comes out as `std::vector<auto>`, which is not a type; a dict entry
comes out as `auto{{...}}`, which is not c++ either. Storing a str needs the type for a
different reason: the constant is a view where it was declared, and only something that
knows that can wrap it.

The int is here beside the str because the gap is not about str: `[LIMIT]` fails exactly
the same way, which is what says the cause is the missing type rather than the spelling
of a str constant.

Reading one without storing it - printing it, adding to it inside a print, passing it to
a function - worked throughout, so those are not what this test is about; they are here
only to show the two kinds of position side by side.
"""

from vals import LABEL
from vals import LIMIT
from vals import doubled


def main() -> None:
    """Store an imported constant in every position that needs its type"""
    joined = LABEL + "!"
    placed = f"<{LABEL}>"
    words = [LABEL]
    keyed = {LABEL: LIMIT}
    paired = (LABEL, LIMIT)
    numbers = [LIMIT]
    print(joined)
    print(placed)
    print(words)
    print(keyed)
    print(paired)
    print(numbers)
    print(LABEL)
    print(doubled(LIMIT))


if __name__ == '__main__':
    main()
