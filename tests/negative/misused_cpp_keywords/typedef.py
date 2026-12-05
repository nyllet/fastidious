"""Verify that the c++ keyword typedef cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    typedef = 1
    print(typedef)

if __name__ == '__main__':
    main()
