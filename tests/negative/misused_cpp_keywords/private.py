"""Verify that the c++ keyword private cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    private = 1
    print(private)

if __name__ == '__main__':
    main()
