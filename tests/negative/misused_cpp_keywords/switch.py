"""Verify that the c++ keyword switch cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    switch = 1
    print(switch)

if __name__ == '__main__':
    main()
