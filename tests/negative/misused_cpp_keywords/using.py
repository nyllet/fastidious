"""Verify that the c++ keyword using cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    using = 1
    print(using)

if __name__ == '__main__':
    main()
