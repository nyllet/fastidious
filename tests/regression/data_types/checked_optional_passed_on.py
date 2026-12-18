"""An optional str, checked, passed to a function that takes a str

Once `found is not None` has been asked, the optional is handed over as the str it
holds: the call is checked against the parameter as a str, and the c++ reaches into
the optional for it.
"""


def find(wanted: str, where: str) -> str | None:
    """The wanted text where it is found, or None"""
    if wanted in where:
        return wanted
    return None


def shout(text: str) -> str:
    """The text, said loudly"""
    return text + "!"


def main() -> None:
    """Shout what was found"""
    found = find("ell", "hello")
    if found is not None:
        print(shout(found))


if __name__ == '__main__':
    main()
