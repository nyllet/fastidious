"""Verify that the c++ keyword inline cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    inline = 1
    print(inline)

if __name__ == '__main__':
    main()
