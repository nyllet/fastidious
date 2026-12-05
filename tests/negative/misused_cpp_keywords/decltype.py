"""Verify that the c++ keyword decltype cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    decltype = 1
    print(decltype)

if __name__ == '__main__':
    main()
