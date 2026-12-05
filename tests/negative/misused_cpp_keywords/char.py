"""Verify that the c++ keyword char cannot be used as a name in fastidious"""

def looping_through_a_string() -> None:
    """iterate over a string, but using an invalid name"""
    for char in "hello":  # 'char' would collide with a c++ keyword
        print(char)

def main() -> None:
    """call relevant functions"""
    looping_through_a_string()

if __name__ == '__main__':
    main()
