"""Verify that the c++ keyword xor cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    xor = 1
    print(xor)

if __name__ == '__main__':
    main()
