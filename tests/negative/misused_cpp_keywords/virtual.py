"""Verify that the c++ keyword virtual cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    virtual = 1
    print(virtual)

if __name__ == '__main__':
    main()
