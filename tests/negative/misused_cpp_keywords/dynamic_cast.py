"""Verify that the c++ keyword dynamic_cast cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    dynamic_cast = 1
    print(dynamic_cast)

if __name__ == '__main__':
    main()
