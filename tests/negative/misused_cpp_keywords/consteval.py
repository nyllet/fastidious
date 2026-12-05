"""Verify that the c++ keyword consteval cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    consteval = 1
    print(consteval)

if __name__ == '__main__':
    main()
