"""Verify that the c++ keyword or_eq cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    or_eq = 1
    print(or_eq)

if __name__ == '__main__':
    main()
