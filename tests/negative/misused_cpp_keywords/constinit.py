"""Verify that the c++ keyword constinit cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    constinit = 1
    print(constinit)

if __name__ == '__main__':
    main()
