"""Verify that the c++ keyword char32_t cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    char32_t = 1
    print(char32_t)

if __name__ == '__main__':
    main()
