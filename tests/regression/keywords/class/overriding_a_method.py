"""A derived class's method answering in place of the base's

python looks a method up on the object, so the base's own 'introduction' calling
'self.speak()' reaches the derived class's 'speak' when the object is a Dog, and so
does a function handed a Dog where it declared an Animal. In c++ that is a virtual
function, which the derived class marks 'override'; the base's is written 'virtual'
because something overrides it. 'super().speak()' is the base's version, which c++
names 'Animal::speak()'.

An override that changes the object makes the base's version non-const as well, a
virtual function and its overrides having to agree - and a function calling it on a
Greeter it was handed takes that Greeter by plain reference.
"""


class Animal:
    """Something with a name that makes a sound"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def speak(self) -> str:
        """Make a sound"""
        return f"{self.name} makes a sound."

    def introduction(self) -> str:
        """Say who this is, in its own voice"""
        return f"Meet {self.name}: {self.speak()}"


class Dog(Animal):
    """An animal that barks"""

    def __init__(self, name: str, breed: str) -> None:
        """Let the base keep the name, and remember the breed"""
        super().__init__(name)
        self.breed = breed

    def speak(self) -> str:
        """Bark rather than make a sound"""
        return f"{self.name} the {self.breed} barks!"

    def both(self) -> str:
        """Make the base's sound and then its own"""
        return f"{super().speak()} {self.speak()}"


class Greeter:
    """Something that greets"""

    def __init__(self, name: str) -> None:
        """Remember who greets"""
        self.name = name

    def greet(self) -> str:
        """Say hello, changing nothing"""
        return f"Hello from {self.name}."

    def twice(self) -> str:
        """Greet two times"""
        first = self.greet()
        second = self.greet()
        return f"{first} {second}"


class CountingGreeter(Greeter):
    """Something that greets and keeps count"""

    def __init__(self, name: str) -> None:
        """Start the count at zero"""
        super().__init__(name)
        self.count = 0

    def greet(self) -> str:
        """Say hello, and count it"""
        self.count = self.count + 1
        return f"Hello number {self.count} from {self.name}."


def introduce(animal: Animal) -> str:
    """Introduce any animal"""
    return animal.introduction()


def greet_twice(greeter: Greeter) -> str:
    """Have any greeter greet two times"""
    return greeter.twice()


def main() -> None:
    """Call the overridden method every way there is"""
    my_dog = Dog("Buddy", "Golden Retriever")
    generic = Animal("Felix")
    print(my_dog.speak())
    print(my_dog.introduction())
    print(introduce(my_dog))
    print(introduce(generic))
    print(my_dog.both())
    greeter = CountingGreeter("Ada")
    print(greeter.twice())
    print(greet_twice(greeter))
    print(greeter.count)


if __name__ == '__main__':
    main()
