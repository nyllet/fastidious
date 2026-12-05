"""An annotated assignment whose value is a name, not a literal

This is the shape a check in the wrong pass is blind to. SemanticValidator runs
**before** TypeInferenceVisitor, which is where a name gets its type, so a rule asking
there sees Unknown and lets the assignment through:

    x: str = 0        a literal carries its own type, so any pass can judge it
    value = 1.5
    x: str = value    the name has no type until the later pass gives it one

mypy rejects both as `Incompatible types in assignment`. Unchecked, the second reaches
the c++ compiler instead - `std::string number = value;` has no conversion - which
complains about a language the author did not write.

The second case here is the same shape through a different door: a `with` variable is
typed by TypeInferenceVisitor too, so `handle` is Unknown to any earlier pass.

Both diagnostics come from that one pass, which is why a single file can hold both -
`main` stops after a pass reports.
"""


def main() -> None:
    """Assign a float and a file to a str annotation, by name in each case"""
    value = 1.5
    number: str = value
    print(number)
    with open("/etc/hostname", "r", encoding="utf-8") as handle:
        name: str = handle
        print(name)


if __name__ == '__main__':
    main()
