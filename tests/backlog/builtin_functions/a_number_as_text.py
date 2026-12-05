"""A number written as text

`fastidious::to_string` already answers '2' and '3.14' exactly as python does, the
shortest text that reads back as the same value having been settled when floats were
printed. So this is lowering recognising the call, the name carrying `format.hpp`
through `ir::NameExpr::setRuntimeHeader()`, and the call answering Str.

**A bool is the one value where the two would disagree.** python's `str(True)` is 'True'
where fastidious writes a bool as 1 - see `tests/extensions/bool_prints_the_cpp_way.py`.
So either str() of a bool is refused or the extension decides it too, which is a decision
to take before the work rather than after.

`tests/negative/builtin_functions/unnecessary_str_in_a_print.py` is the shape that is
refused for good: print converts already, so a str() there does nothing.
"""


def main() -> None:
    """Join a number onto some text"""
    count = 2
    print("n=" + str(count))


if __name__ == '__main__':
    main()
