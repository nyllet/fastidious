"""Verify that the c++ keyword extern cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    extern = 1
    print(extern)

if __name__ == '__main__':
    main()
