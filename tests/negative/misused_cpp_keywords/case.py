"""Verify that the c++ keyword case cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    case = 1
    print(case)

if __name__ == '__main__':
    main()
