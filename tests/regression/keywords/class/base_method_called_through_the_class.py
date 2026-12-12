"""A base's version of a method, called on a derived object through the class

'Animal.speak(my_dog)' is the method as 'Animal' declares it, run on 'my_dog' with
the override passed by. c++ says the same thing with a qualified name,
'my_dog.Animal::speak()', which calls that one function rather than the one the
object's class would choose. Inside a method of the derived class the object is
'self', which c++ reaches as 'this'.
"""


class Animal:
    """Base class (parent class)"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def speak(self) -> str:
        """Base method to be overridden"""
        return f"{self.name} makes a sound."

    def greet(self, other: str) -> str:
        """Greet someone by name"""
        return f"{self.name} greets {other}."


class Dog(Animal):
    """Derived class (child class) inheriting from Animal"""

    def __init__(self, name: str, breed: str) -> None:
        """Let the base keep the name, and remember the breed"""
        super().__init__(name)
        self.breed = breed

    def speak(self) -> str:
        """Override the speak method"""
        return f"{self.name} the {self.breed} barks!"

    def greet(self, other: str) -> str:
        """Greet the way a dog does"""
        return f"{self.name} wags at {other}."

    def both(self) -> str:
        """Make the base's sound through the class, and then its own"""
        return f"{Animal.speak(self)} {self.speak()}"


def main() -> None:
    """Create an instance of the derived class"""
    my_dog = Dog("Buddy", "Golden Retriever")
    print(my_dog.speak())
    print(Animal.speak(my_dog))
    print(my_dog.greet("Rex"))
    print(Animal.greet(my_dog, "Rex"))
    print(my_dog.both())


if __name__ == '__main__':
    main()
