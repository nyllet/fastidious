"""Verify that the c++ keyword typeid cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    typeid = 1
    print(typeid)

if __name__ == '__main__':
    main()
