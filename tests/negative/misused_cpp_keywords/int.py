"""Verify that the c++ keyword int cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    int = 1
    print(int)

if __name__ == '__main__':
    main()
