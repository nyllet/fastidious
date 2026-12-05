"""Verify that the c++ keyword template cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    template = 1
    print(template)

if __name__ == '__main__':
    main()
