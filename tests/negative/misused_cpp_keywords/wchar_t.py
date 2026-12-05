"""Verify that the c++ keyword wchar_t cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    wchar_t = 1
    print(wchar_t)

if __name__ == '__main__':
    main()
