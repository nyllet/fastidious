"""Define an exception of its own, raise it and catch it

A class derived from Exception is a std::runtime_error in c++, which carries the
message it was built with and answers it from what() - the text python writes for
the exception. 'raise' is 'throw', and 'except X as e' catches by const reference,
so an exception of a class derived from X arrives whole.
"""


class CustomError(Exception):
    """A custom exception for demonstration purposes"""

    def __init__(self, message: str) -> None:
        """Keep the message, as the base and as an attribute of its own"""
        super().__init__(message)
        self.message = message


class EmptyNameError(CustomError):
    """Raised for a name with nothing in it"""


def check_value(value: int) -> str:
    """Raise the custom exception for zero, and describe anything else"""
    if value == 0:
        raise CustomError("Value cannot be zero!")
    return f"Value is: {value}"


def check_name(name: str) -> str:
    """Raise an exception of a derived class, caught as its base"""
    if not name:
        raise EmptyNameError("A name cannot be empty!")
    return f"Name is: {name}"


def main() -> None:
    """Call each check with a good value and a bad one"""
    try:
        print(check_value(5))
        print(check_value(0))
        print("not reached")
    except CustomError as e:
        print(f"Caught an error: {e}")
        print(e.message)
    try:
        print(check_name("Ada"))
        print(check_name(""))
    except CustomError as e:
        print(e)


if __name__ == '__main__':
    main()
