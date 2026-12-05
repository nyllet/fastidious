"""A fastidious_type comment naming a type c++ does not have

**python and pylint are both content** - it is an ordinary comment to them, and this
file scores 10.00/10.

fastidious reads it, and refuses a spelling it does not know rather than ignoring the
request. Silently dropping a directive the author wrote would leave them with the wrong
c++ type and no hint why, so the diagnostic names every type it does know.

**Those names are spelled exactly as c++ spells the type.** There is no translation
layer: the point of the comment is to name the c++ type wanted rather than to learn a
second vocabulary for it.

The ones that do work are tests/regression/data_types/integer_widths.py, except the
char family, which is tests/extensions/char_prints_as_a_character.py. The deprecated
python spelling `# type: int` is refused separately, by old_style_type_hint.py.
"""


def main() -> None:
    """Ask for a type that does not exist"""
    count = 0  # fastidious_type: banana
    print(count)


if __name__ == '__main__':
    main()
