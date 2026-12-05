"""Verify that the c++ keyword static_cast cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    static_cast = 1
    print(static_cast)

if __name__ == '__main__':
    main()
