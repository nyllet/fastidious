"""A class derived from another, with what it inherits used through it

A derived class is the base it names plus what it adds. Its constructor hands the
base its part of the arguments through 'super().__init__' first, which is where c++
builds a base: in the constructor's initializer list, before anything else runs.
What the base sets on 'self' belongs to the base, and the derived class reaches it,
and may change it, without declaring it again. A class with no __init__ of its own
is built by its base's.
"""


class Animal:
    """Something with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def introduction(self) -> str:
        """Say who this is"""
        return f"This is {self.name}."

    def greeting(self, other: str) -> str:
        """Greet someone by name"""
        return f"{self.name} greets {other}."


class Dog(Animal):
    """An animal of some breed"""

    def __init__(self, name: str, breed: str) -> None:
        """Let the base keep the name, and remember the breed"""
        super().__init__(name)
        self.breed = breed

    def description(self) -> str:
        """Use an attribute of the base beside one of its own"""
        return f"{self.name} is a {self.breed}."

    def rename(self, name: str) -> None:
        """Change what the base keeps"""
        self.name = name


class Puppy(Dog):
    """A dog that is built the way any dog is"""

    def age(self) -> str:
        """Say how old a puppy is"""
        return f"{self.name} is young."


def main() -> None:
    """Build a dog and a puppy and call a method of each class on them"""
    my_dog = Dog("Buddy", "Golden Retriever")
    print(my_dog.introduction())
    print(my_dog.greeting("Rex"))
    print(my_dog.description())
    my_dog.rename("Max")
    print(my_dog.name)
    puppy = Puppy("Bella", "Beagle")
    print(puppy.description())
    print(puppy.age())


if __name__ == '__main__':
    main()
