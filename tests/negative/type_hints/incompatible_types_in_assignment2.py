"""Incompatible types in assignment"""

def main() -> None:
    """Assign an integer to a variable declared as string"""
    y: str = "hello"
    y = 0
    print(y)

if __name__ == '__main__':
    main()
