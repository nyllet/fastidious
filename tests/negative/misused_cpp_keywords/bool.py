"""Verify that the c++ keyword bool cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    bool = 1
    print(bool)

if __name__ == '__main__':
    main()
