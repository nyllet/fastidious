"""A name c++ reserves, written into the output as the author spelled it

[lex.name]/3 reserves every identifier holding a double underscore anywhere, every one
beginning with an underscore followed by a capital, and at global scope every one
beginning with an underscore. fastidious passes this one straight through:

    inline constexpr auto MY__LIMIT = 1;
    int counted(int my__width) { auto my__local = my__width + MY__LIMIT; ... }

Nothing goes wrong today and nothing promises not to - a standard library may define any
of them as a macro, and then the program stops compiling for a reason written in neither
language the author used.

**python prints 3, mypy --strict is clean and pylint scores it 10.00/10**, so this is
fastidious being stricter on its own account, for the reason it already refuses a c++
keyword as a name: the generated code has to be c++ that is allowed to exist, not merely
c++ that happens to compile today.

**Only the double underscore is open, and that is why this file holds nothing else.**
The other two spellings the rule would cover are refused already, each by a rule of its
own with a better message than this one could have: `_Version` at module level is told it
is a constant and wants upper case, and a `_Width` that is read is told that a leading
underscore says the name is there to be ignored.

What is refused today is `__name` outside a class, and that is a different rule - it is
about asking for privacy where there is nothing to be private from, not about what c++
reserves. See tests/negative/private_names/.

The real answer is a namespace per module, which would settle this, the name the C
library answers to, and the c++ keyword rule together. Refusing the spelling is the
narrow one.
"""
MY__LIMIT = 1


def counted(my__width: int) -> int:
    """Answer what it is given, plus the limit"""
    my__local = my__width + MY__LIMIT
    return my__local


def main() -> None:
    """Print a number worked out through reserved names"""
    print(counted(2))


if __name__ == '__main__':
    main()
