"""Verify that the classmethod decorator works as expected

**Waiting for decorators**: `@` is a token the grammar has no rule for, so this stops
at `unexpected AT`, the same place decorators/staticmethod.py stops.

fastidious reports one error and stops, so everything above the decorator has to be
something it already accepts, or this waits on the wrong thing.
"""

class Pizza:
    """The much needed pizza class"""
    def __init__(self, ingredients: list[str]):
        self.ingredients = ingredients

    def describe(self) -> str:
        """Create string from list of ingredients"""
        return f"This pizza has {len(self.ingredients)} ingredients"

    @classmethod
    def create_pepperoni(cls) -> 'Pizza':
        """Create a Pizza instance"""
        return cls(["tomato sauce", "mozzarella", "pepperoni"])

def main() -> None:
    """Call the class method"""
    pepperoni_pizza = Pizza.create_pepperoni()
    print(pepperoni_pizza.describe())  # Output: This pizza has: tomato sauce, mozzarella, pepperoni

if __name__ == '__main__':
    main()
