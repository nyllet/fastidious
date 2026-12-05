"""Verify that the c++ keyword friend cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    friend = 1
    print(friend)

if __name__ == '__main__':
    main()
