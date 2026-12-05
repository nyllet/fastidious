"""Verify that the c++ keyword export cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    export = 1
    print(export)

if __name__ == '__main__':
    main()
