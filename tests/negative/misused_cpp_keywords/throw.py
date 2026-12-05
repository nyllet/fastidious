"""Verify that the c++ keyword throw cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    throw = 1
    print(throw)

if __name__ == '__main__':
    main()
