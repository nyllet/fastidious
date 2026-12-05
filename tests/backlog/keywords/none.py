"""Verify some common usages of None"""

import random

def greet(name: str | None =None) -> None:
    """print a greeting"""
    if name is None:
        print("Hello, stranger!")
    else:
        print(f"Hello, {name}!")


def checking_for_none() -> None:
    """print 'Value is None'"""
    value = None

    if value is None:
        print("Value is None")
    else:
        print("Value is not None")


def initializing_variables() -> None:
    """initialize a variable to None"""
    user_input = None

    while user_input is None:
        user_input = random.choice(["", "banana", ""])
        if not user_input:
            user_input = None

    print(f"You entered: {user_input}")

class Person:
    """In classes, None is often used to initialize attributes that may or may not be set later"""
    def __init__(self, name: str):
        self.name = name
        self.age = None  # Age is optional

def placeholder_for_optional_attributes() -> None:
    """instantiate a class without setting all its attributes"""
    person = Person("Alice")
    if person.age:
        print(person.age)
    else:
        print("Alice's age is unknown")

def filtering_out_none_values() -> None:
    """In data processing, None is often used to filter out missing or invalid values"""
    data = [1, 2, None, 4, None, 5]
    filtered_data = [x for x in data if x is not None]
    print(filtered_data)  # Output: [1, 2, 4, 5]

def checking_for_missing_keys_in_dictionaries() -> None:
    """When using dict.get(), you can specify None as a default value for missing keys"""

    person = {"name": "Alice", "age": 30}

    name = person.get("name")
    address = person.get("address", None)  # Returns None if key doesn't exist

    print(name)      # Output: Alice
    print(address)   # Output: None

def replacing_none_with_a_default_value() -> None:
    """You can use the or operator to replace None with a default value"""

    value = None
    default_value = "default"

    result = value or default_value
    print(result)  # Output: default


def main() -> None:
    """the main function"""
    greet()          # Output: Hello, stranger!
    greet("Alice")   # Output: Hello, Alice!
    checking_for_none()
    initializing_variables()
    placeholder_for_optional_attributes()
    filtering_out_none_values()
    checking_for_missing_keys_in_dictionaries()
    replacing_none_with_a_default_value()

if __name__ == '__main__':
    main()
