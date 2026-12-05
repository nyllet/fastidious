"""A class attribute is declared as the author wrote it, not as its literal happens to be

A class attribute is declared from `getDeclaredType()` - the `# fastidious_type:` hint
first, then the annotation - which is what a local variable is declared from too. Asking
the *value* for its type instead drops everything the author said about it:

    ratio: float = 2                            static inline constexpr int ratio = 2;
    limit = 0  # fastidious_type: unsigned long  static inline constexpr int limit = 0;

**The annotation case is what this file can prove.** `f"{ratio:.2f}"` becomes
`std::format("{:.2f}", ratio)`, and a `.2f` spec against an `int` is a **compile error**
in c++26 - `std::basic_format_string` is consteval, so it is caught while building the
generated project rather than at runtime. Printing the value alone would prove nothing:
an `int 2` and a `double 2` both print `2`.

**The `# fastidious_type:` case cannot be proven from stdout.** An `unsigned long 0`
and an `int 0` print the same text, and the one difference that would show is an
overflow, which is undefined behaviour and has no place in a test. So it is pinned
instead: `class_attribute_declared_types.expected-cpp` holds what fastidious
wrote, `static inline constexpr unsigned long limit = 0;` among it, and the gate diffs
the two on every run. `label` is in the same pin as
`static inline constexpr std::string_view label = "round";` - a str written out is held
as a view, a `std::string` not being something c++ can hold in a constant.

The rule that catches a *wrong* declaration is in
tests/negative/type_hints/class_attribute_of_the_wrong_type.py. Both depend on the two
passes walking a class attribute at all, which `visit(ClassDef)` does only because it
iterates the attributes as well as the methods.
"""


class Circle:
    """A circle with some declared constants"""

    ratio: float = 2
    label: str = "round"
    limit = 0  # fastidious_type: unsigned long

    def __init__(self, name: str) -> None:
        """Name this circle"""
        self.name = name


def main() -> None:
    """Read each declared attribute back through an instance"""
    circle = Circle("the only one")
    print(circle.name)
    print(f"{circle.ratio:.2f}")
    print(circle.label)
    print(circle.limit)


if __name__ == '__main__':
    main()
