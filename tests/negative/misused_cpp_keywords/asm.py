"""Verify that the c++ keyword asm cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    asm = 1
    print(asm)

if __name__ == '__main__':
    main()
