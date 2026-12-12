"""Verify that python's exceptions other than three are refused for now

Exception, ValueError and IndexError each have a counterpart in <stdexcept> that
lands where python's would. KeyError has none of its own yet: std::out_of_range is
what a dict's at() throws, and that is IndexError's already, so 'except KeyError'
would catch an index past the end as well.

The expected diagnostic is checked in beside this file.
"""


def lookup(key: str) -> int:
    """Refuse every key"""
    if key != "a":
        raise KeyError(key)
    return 1


def main() -> None:
    """Look a key up"""
    print(lookup("a"))


if __name__ == '__main__':
    main()
