"""Verify that the c++ keyword static cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    static = 1
    print(static)

if __name__ == '__main__':
    main()
