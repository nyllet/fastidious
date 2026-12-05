"""Verify that the c++ keyword char8_t cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    char8_t = 1
    print(char8_t)

if __name__ == '__main__':
    main()
