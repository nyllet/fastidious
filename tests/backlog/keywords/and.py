"""Some basic tests of the 'and' keyword

NOT SUPPORTED YET, for two reasons. `>` and `>=` do not parse, and several of these
functions compare with them. And `and` used as a value answers one of its operands -
`"hello" and "world"` is `"world"` - which waits on what
tests/backlog/keywords/or_operator.py waits on. Used as a condition it already works;
see tests/regression/keywords/and_or_as_conditions.py.
"""


def basic_usage() -> None:
    """compare boolean expressions"""
    x = 5
    y = 10

    if x > 0 and y > 0:
        print("Both x and y are positive.")  # This will print


def checking_multiple_conditions() -> None:
    """compare boolean expressions"""
    age = 25
    has_ticket = True

    if age >= 18 and has_ticket:
        print("You can enter the event.")  # This will print
    else:
        print("You cannot enter.")


def combining_conditions_in_a_loop() -> None:
    """print even numbers from a list"""
    numbers = [1, 2, 3, 4, 5]

    for num in numbers:
        if num % 2 == 0 and num > 2:
            print(f"{num} is an even number greater than 2.")  # This will print for 4


def is_valid_username(username: str, password: str) -> bool:
    """validate string lengths"""
    return len(username) >= 5 and len(password) >= 8


def using_and_in_a_function(username: str, password: str) -> None:
    """call a boolean function"""
    if is_valid_username(username, password):
        print("Username and password are valid.")  # This will print
        print(is_valid_username(username, password))
    else:
        print("Invalid username or password.")


def nested_and_conditions() -> None:
    """two ands in the same expression"""
    temperature = 22
    is_sunny = True
    is_weekend = False

    if temperature > 20 and is_sunny and not is_weekend:
        print("It's a perfect day for outdoor activities!")  # This will print


def using_and_with_lists() -> None:
    """checking membership in lists"""
    fruits = ["apple", "banana", "cherry"]
    color = "red"

    if color == "red" and "apple" in fruits:
        print("The fruit is red and 'apple' is in the list.")  # This will print


def and_return_a_string() -> None:
    """and returns a string"""
    result = "hello" and "world"
    print(result)  # Output: "world"


def and_returns_a_list() -> None:
    """and with lists"""
    result = [] and [1, 2, 3]
    print(result)  # Output: []


def and_returns_an_integer() -> None:
    """and with integers"""
    result = 5 and 10
    print(result)  # Output: 10


def and_returns_none() -> None:
    """and with None"""
    result = None and "hello"
    print(result)  # Output: None


class MyClass:
    """Simple class"""
    def __str__(self) -> str:
        return "Custom Object"


def and_returns_a_custom_object() -> None:
    """and with a custom object"""
    obj = MyClass()
    result = obj and "hello"
    print(result)  # Output: "hello"
    result = "hello" and obj
    print(result)


def main() -> None:
    """call all the above functions"""
    basic_usage()
    checking_multiple_conditions()
    combining_conditions_in_a_loop()
    username = "eco_user"
    password = "secure123"
    using_and_in_a_function(username, password)
    nested_and_conditions()
    using_and_with_lists()
    and_return_a_string()
    and_returns_a_list()
    and_returns_an_integer()
    and_returns_none()
    and_returns_a_custom_object()


if __name__ == '__main__':
    main()
