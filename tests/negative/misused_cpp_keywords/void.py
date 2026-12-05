"""Verify that the c++ keyword void cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    void = 1
    print(void)

if __name__ == '__main__':
    main()
