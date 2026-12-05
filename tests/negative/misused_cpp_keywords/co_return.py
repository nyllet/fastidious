"""Verify that the c++ keyword co_return cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    co_return = 1
    print(co_return)

if __name__ == '__main__':
    main()
