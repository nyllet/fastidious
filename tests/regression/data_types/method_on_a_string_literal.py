"""A str method called straight on a literal

A python str literal is a str like any other and carries every method; a c++ string
literal is a `const char[]`, which has no members at all. So `"hello".startswith("h")`
reaches the generated source as `"hello".starts_with("h")` unless the literal is given
the `std::string` the python already means - *request for member 'starts_with' in
"hello", which is of non-class type 'const char [6]'*, about a type the author never
wrote.

The wrapping is only for a literal. A str held in a name is already a `std::string`,
and wrapping that would copy it for nothing.

`strip` is here beside `startswith` because the two take different roads: one becomes
a call to the runtime header with the receiver as its argument, the other a member
call on the receiver itself, and only the second would have been caught by testing the
first.
"""


def main() -> None:
    """Call both kinds of str method on a literal"""
    print("  padded  ".strip())
    if "hello world".startswith("hello"):
        print('it starts with hello')
    else:
        print('it does not')


if __name__ == '__main__':
    main()
