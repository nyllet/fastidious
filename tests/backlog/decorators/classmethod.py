"""Verify that the classmethod decorator works as expected

**Waiting for '@classmethod'**, which fastidious reads as a decorator and then turns
away: '@staticmethod' is the only one it has a c++ meaning for. A class method is
handed the class rather than an instance, and what it does with it - calling the
constructor through 'cls' - is what has no spelling here.

The return type is written 'Pizza' rather than quoted, which python has allowed inside
the class since annotations stopped being evaluated where they stand. fastidious has
no rule for the quoted form, so writing it that way would make this wait on something
else: it reports one error and stops, so everything above the decorator has to be
something it already accepts.
"""

class Pizza:
    """The much needed pizza class"""
    def __init__(self, ingredients: list[str]):
        self.ingredients = ingredients

    def describe(self) -> str:
        """Create string from list of ingredients"""
        return f"This pizza has {len(self.ingredients)} ingredients"

    @classmethod
    def create_pepperoni(cls) -> Pizza:
        """Create a Pizza instance"""
        return cls(["tomato sauce", "mozzarella", "pepperoni"])

def main() -> None:
    """Call the class method"""
    pepperoni_pizza = Pizza.create_pepperoni()
    print(pepperoni_pizza.describe())  # Output: This pizza has: tomato sauce, mozzarella, pepperoni

if __name__ == '__main__':
    main()
