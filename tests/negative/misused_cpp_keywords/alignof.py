"""Verify that the c++ keyword alignof cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    alignof = 1
    print(alignof)

if __name__ == '__main__':
    main()
