"""Verify that the c++ keyword union cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    union = 1
    print(union)

if __name__ == '__main__':
    main()
