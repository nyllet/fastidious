"""Verify that a format width or precision too large for std::format is refused

python pads `f"{count:050000162}"` out to fifty million characters, and mypy and
pylint are content. c++'s std::format checks the spec while compiling, and libstdc++
keeps a width and a precision in sixteen bits, so the generated project would not
compile. tests/regression/data_types/widest_format_spec.py is the widest that works.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Pad a number further than c++ can"""
    count = 42
    ratio = 0.5
    print(len(f"~{count:050000162}"))
    print(len(f"{ratio:.65536f}"))


if __name__ == '__main__':
    main()
