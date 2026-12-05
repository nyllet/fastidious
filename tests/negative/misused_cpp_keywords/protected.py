"""Verify that the c++ keyword protected cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    protected = 1
    print(protected)

if __name__ == '__main__':
    main()
