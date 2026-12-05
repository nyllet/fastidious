"""Define a Dog class and use it wisely"""


class Dog:
    """A dog defined as a class"""
    species = "Canis familiaris"  # Class attribute (shared by all instances)

    def __init__(self, name: str, age: int):
        self.name = name
        self.age = age

    def bark(self) -> str:
        """Create and return a woof"""
        return f"{self.name} says woof!"

    def description(self) -> str:
        """return a short description of the dog"""
        return f"{self.name} is {self.age} years old."


def main() -> None:
    """create a dog and make it bark"""
    my_dog = Dog("Rex", 3)  # Create an instance of Dog

    print(my_dog.description())  # Output: Rex is 3 years old.
    print(my_dog.bark())         # Output: Rex says woof!
    print(my_dog.species)        # Output: Canis familiaris


if __name__ == '__main__':
    main()
