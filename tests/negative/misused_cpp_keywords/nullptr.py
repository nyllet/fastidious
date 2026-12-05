"""Verify that the c++ keyword nullptr cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    nullptr = 1
    print(nullptr)

if __name__ == '__main__':
    main()
