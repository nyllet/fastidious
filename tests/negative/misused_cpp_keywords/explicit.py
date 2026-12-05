"""Verify that the c++ keyword explicit cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    explicit = 1
    print(explicit)

if __name__ == '__main__':
    main()
