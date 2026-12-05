"""Verify that the c++ keyword short cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    short = 1
    print(short)

if __name__ == '__main__':
    main()
