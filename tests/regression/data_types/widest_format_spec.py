"""The widest width and the longest precision a format spec may ask for

std::format reads a spec while compiling, and libstdc++ keeps a width and a
precision in sixteen bits, so these are the largest both languages agree on - see
tests/negative/datatypes/format_width_cpp_cannot_take.py for one past them. The
lengths are printed rather than the text, which is mostly padding.
"""


def main() -> None:
    """Print how long the widest and the most precise placeholders come out"""
    count = 42
    ratio = 0.5
    print(len(f"{count:65535}"))
    print(len(f"{ratio:.65535f}"))


if __name__ == '__main__':
    main()
