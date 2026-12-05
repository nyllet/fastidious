"""Verify that the c++ keyword double cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    double = 1
    print(double)

if __name__ == '__main__':
    main()
