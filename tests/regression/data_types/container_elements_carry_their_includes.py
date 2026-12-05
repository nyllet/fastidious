"""An element of a container brings its own include, not just the container's

A list needs <vector> and a dict needs fastidious/dict.hpp, but what the elements
need is a separate question: 'text.strip()' becomes fastidious::strip, which lives in
fastidious/str.hpp, and nothing else in this program asks for that header. A container
that answered only its own include would generate c++ calling a function it never
declared - accepted by fastidious, refused by the c++ compiler.

Each container is read back through a single element rather than printed whole. A
printed container goes through fastidious::to_string, which drags in format.hpp, and
dict.hpp includes format.hpp as well - so a test that printed one would pass while the
element's own header is missing.
"""


def padded() -> str:
    """Answer a string with spaces at both ends"""
    return "  padded  "


def main() -> None:
    """Put a stripped string in each kind of container and read it back"""
    values = [padded().strip()]
    print(values[0])
    pair = (padded().strip(), 1)
    print(pair[0])
    table = {"key": padded().strip()}
    print(table["key"])
    seen = {padded().strip()}
    print(len(seen))


if __name__ == '__main__':
    main()
