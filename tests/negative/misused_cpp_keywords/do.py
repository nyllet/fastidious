"""Verify that the c++ keyword do cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    do = 1
    print(do)

if __name__ == '__main__':
    main()
