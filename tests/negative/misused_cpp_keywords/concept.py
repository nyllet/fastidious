"""Verify that the c++ keyword concept cannot be used as a name in fastidious"""

def main() -> None:
    """Use a c++ keyword as a name, which python allows and c++ does not"""
    concept = 1
    print(concept)

if __name__ == '__main__':
    main()
