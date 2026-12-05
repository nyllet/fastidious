"""A root module's str constants, and the headers they ask for

A module level str constant is spelled `constexpr std::string_view`, which lives in
`<string_view>` rather than in `<string>`. A value the generated code has to build is
not a constant expression, so it stays a `std::string` and asks for `<string>` - and a
module holding both asks for both.

**A name is enough on its own and not as an operand.** `COPY = LABEL` is the constant
`LABEL` under another name, so it is a view too. `GREETING = LABEL + "!"` is not: a
view has no `operator+`, so the characters have to be owned before anything is added to
them, and the declaration is the `std::string` that owns them.

**The annotated form is the one worth writing down.** `LABEL: str = "capped"` says the
same thing as the bare assignment, and an annotation is answered before a value is ever
looked at - so a rule that reads only the value gets this line wrong while getting the
line above it right.

**A number constant whose value is a name is not `constexpr`, and could be.** The str
half is decided because a constant written out carries the `std::string_view` spelling on
its symbol, so a name resolving to a view stands for a constant written out. A number
carries no such mark - `LIMIT = 10` and `USER = getenv("USER")` are both spelled `auto` -
so `COPY = LIMIT` comes out `inline const` where it could be `inline constexpr`. Telling
the two apart means deciding the constants in dependency order, which is a pass rather
than a condition, and the gain is the one the str half already took: a constant
expression stands where a constant expression is wanted, as an array bound or in a
`static_assert`, which a `const` does not. Whatever is added has to go through
`loweredForDeclaration()`, which an assignment and a class attribute both ask, or the two
answer differently.

The header a declaration needs cannot be seen by running the program: libstdc++ supplies
`<string_view>` through `<iostream>` whether or not it was asked for, and the text prints
the same either way. It is libc++ that refuses it, so `module_level_str_constants.expected-cpp`
is what checks it here.
"""

MESSAGE = "hello world!"
LABEL: str = "capped"
JOINED = "head-" + "tail"
COPY = LABEL
GREETING = LABEL + "!"


def main() -> None:
    """Print each constant"""
    print(MESSAGE)
    print(LABEL)
    print(JOINED)
    print(COPY)
    print(GREETING)


if __name__ == '__main__':
    main()
