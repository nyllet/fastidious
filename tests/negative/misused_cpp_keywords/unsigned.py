"""Verify that the c++ keyword unsigned cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    unsigned = 1
    print(unsigned)

if __name__ == '__main__':
    main()
