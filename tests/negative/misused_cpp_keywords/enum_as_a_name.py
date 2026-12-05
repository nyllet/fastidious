"""Verify that the c++ keyword enum cannot be used as a name in fastidious

The file is not called enum.py because python has a module of that name, and
fastidious refuses to redefine one - which would hide what this test is about.
"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    enum = 1
    print(enum)

if __name__ == '__main__':
    main()
