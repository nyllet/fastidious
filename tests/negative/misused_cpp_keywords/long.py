"""Verify that the c++ keyword long cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    long = 1
    print(long)

if __name__ == '__main__':
    main()
