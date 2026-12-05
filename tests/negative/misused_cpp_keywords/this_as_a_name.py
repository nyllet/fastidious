"""Verify that the c++ keyword this cannot be used as a name in fastidious

The file is not called this.py because python has a module of that name, and
fastidious refuses to redefine one - which would hide what this test is about.
"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    this = 1
    print(this)

if __name__ == '__main__':
    main()
