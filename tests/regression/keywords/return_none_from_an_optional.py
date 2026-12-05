"""Returning None from a function that answers an optional

`return None` is the only way to answer the empty optional, and the one place a None
survives to code generation, where `visit(ir::NoneExpr)` spells it `std::nullopt`. A
bare `return` would not compile here:

    std::optional<int> lookup(int wanted) {
      if (wanted == 1) { return wanted; }
      return;                       error: return-statement with no value
    }

So codegen has to carry the declared return type while it writes a body - a return
statement has no way of knowing what encloses it.

In a function declared `-> None` the same words are refused, that function having
nothing to answer with - see tests/negative/type_hints/incompatible_return_type.py,
which covers every direction.

`lookup` is given `len(sys.argv)` so that nothing here is a constant cppcheck can fold
away, and it is called twice so that both answers are reached. Each is checked before
it is read: an optional that nothing has proved holds a value cannot be printed, so
the word the program writes for the empty one is its own rather than `None` leaking
out of the runtime header.
"""

import sys


def lookup(wanted: int) -> int | None:
    """Answer the number when it is the one we know, and None when it is not"""
    if wanted == 1:
        return wanted
    return None


def main() -> None:
    """Print the answer for a value that is found and one that is not"""
    found = lookup(len(sys.argv))
    missing = lookup(len(sys.argv) + 1)
    if found is None:
        print('nothing was found')
    else:
        print(found)
    if missing is None:
        print('nothing was found')
    else:
        print(missing)


if __name__ == '__main__':
    main()
