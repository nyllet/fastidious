"""Verify that the c++ keyword typename cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    typename = 1
    print(typename)

if __name__ == '__main__':
    main()
