"""A class attribute read through the class name

`Circle.ratio` reaches a constant of the class rather than of an object, and c++ spells
that `Circle::ratio`: a class attribute is generated `static inline constexpr` where its
type can hold a constant and `static inline const` otherwise, so there is
no object to reach it through.

**Lowering decides it rather than code generation.** Only the symbol table tells a class
name from a variable, and the ir carries none - so `MemberAccessExpr::cloneAsIr()` asks
`SymbolTable::findClass()` and marks the lowered node, and codegen writes `::` for a
marked one and `.` for everything else. Through an instance the question is about the
attribute rather than the receiver - whether the class body bound the name, or a method
bound it through `self` - which the symbol answers, both living in the class's table.

Reading the same attribute through an instance reaches the same constant, and c++ has
no other spelling for a static member - so `circle.ratio` is generated `Circle::ratio`
too. An *instance* attribute is left alone: `circle.name` is written as it stands,
which is what tells the two apart here.

**`self.x` keeps the instance it was written with**, and that is a decision rather than
an omission: a method whose only use of the instance is to read something the class
shares would touch nothing of it, and a member function that touches nothing of its
instance is one cppcheck says should be static - the c++ that the rule about a method
never using `self` exists to keep fastidious from generating. Calling a
*method* through the class name is a different thing - python's unbound form - and is
refused by its own rule in `tests/negative/keywords/class/`.
"""


class Circle:
    """A circle with constants of its own"""

    ratio: float = 2
    label: str = "round"

    def __init__(self, name: str) -> None:
        """Name this circle"""
        self.name = name


def main() -> None:
    """Read the attributes through the class, then through an instance"""
    print(Circle.label)
    circle = Circle("the only one")
    print(circle.name)
    print(f"{Circle.ratio:.2f}")
    print(f"{circle.ratio:.2f}")


if __name__ == '__main__':
    main()
