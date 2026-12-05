"""Verify that the c++ keyword char16_t cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    char16_t = 1
    print(char16_t)

if __name__ == '__main__':
    main()
