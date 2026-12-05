"""Verify that the c++ keyword default cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    default = 1
    print(default)

if __name__ == '__main__':
    main()
