"""Verify that use of the classmethod function is rejected

The expected diagnostic is checked in beside this file, because a non-zero exit on its
own would not say why it was refused.

fastidious reports one error and stops, so everything written above the classmethod()
call has to be something it already accepts. Anything else fails first and this stops
testing what it claims to.
"""

class Pizza:
    """The much needed pizza class"""
    def __init__(self, ingredients: list[str]):
        self.ingredients = ingredients

    def describe(self) -> str:
        """Create string from list of ingredients"""
        return f"This pizza has {len(self.ingredients)} ingredients"

    # Define a class method using the classmethod() function
    create_pepperoni = classmethod(
        lambda cls: cls(["tomato sauce", "mozzarella", "pepperoni"])
    )

def main() -> None:
    """Call the class method"""
    pepperoni_pizza = Pizza.create_pepperoni()
    print(pepperoni_pizza.describe())  # Output: This pizza has: tomato sauce, mozzarella, pepperoni

if __name__ == '__main__':
    main()
