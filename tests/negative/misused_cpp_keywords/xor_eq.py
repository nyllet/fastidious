"""Verify that the c++ keyword xor_eq cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    xor_eq = 1
    print(xor_eq)

if __name__ == '__main__':
    main()
