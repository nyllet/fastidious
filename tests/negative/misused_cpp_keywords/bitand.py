"""Verify that the c++ keyword bitand cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    bitand = 1
    print(bitand)

if __name__ == '__main__':
    main()
