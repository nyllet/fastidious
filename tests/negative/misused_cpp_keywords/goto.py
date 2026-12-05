"""Verify that the c++ keyword goto cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    goto = 1
    print(goto)

if __name__ == '__main__':
    main()
