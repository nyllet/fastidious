"""Verify that the c++ keyword alignas cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    alignas = 1
    print(alignas)

if __name__ == '__main__':
    main()
