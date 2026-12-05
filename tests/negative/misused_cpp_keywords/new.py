"""Verify that the c++ keyword new cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    new = 1
    print(new)

if __name__ == '__main__':
    main()
