"""Verify that the c++ keyword compl cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    compl = 1
    print(compl)

if __name__ == '__main__':
    main()
