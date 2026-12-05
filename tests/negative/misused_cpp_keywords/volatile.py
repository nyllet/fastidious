"""Verify that the c++ keyword volatile cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    volatile = 1
    print(volatile)

if __name__ == '__main__':
    main()
