"""A trailing comma should be allowed before a closing bracket

NOT SUPPORTED YET. fastidious rejects this with

    syntax error, unexpected RSQB

It is the mirror image of the *leading* comma that
tests/negative/syntax/leading_comma_in_a_parameter_list.py refuses - and unlike that
one, python accepts it. All four places a comma can end a list are affected:

    a list literal        [1, 2,]
    call arguments        print(1,)
    a parameter list      def f(a: int,)
    a tuple, a dict, a set

This is the shape black produces for anything it breaks over several lines - its
"magic trailing comma" is what tells it to keep the construct expanded - so it is the
normal way real formatted python looks, not an oddity.

Fixing it means an optional COMMA before the closing bracket of `expression_list`,
`argument_list`, `parameter_list` and the dict/set entry lists. It pairs with implicit
line joining, which fastidious already reads - see
tests/regression/data_types/multi_line_bracketed_expressions.py - and the two together
are what a multi-line collection needs. This is the half still missing.
"""


def main() -> None:
    """Build a list whose last element is followed by a comma"""
    numbers = [1, 2, 3,]
    print(numbers)


if __name__ == '__main__':
    main()
