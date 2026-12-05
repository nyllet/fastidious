"""len() answers the int fastidious types it, so a count stands where an int stands

`std::ssize` answers a `ptrdiff_t`, which is wider than the `int` an Int is spelled as.
Where c++ converts quietly - a declared `int`, arithmetic, an argument, a print -
nothing says so and a count behaves. Where c++ asks for the declared type exactly, it
refuses:

    [len(words)]      std::vector<int>{a ptrdiff_t}, a narrowing conversion

A list and a set are the two that reach it, their literals going through an
`initializer_list`, where a tuple and a dict entry take a constructor and convert on
the way in. So those two are what this test puts a count inside.

**The count through a name is the sharper half.** `counted = len(words)` is spelled
`auto`, so without the cast the name is a `ptrdiff_t` while the symbol table calls it
an Int - and the mismatch surfaces one statement later, in a literal that never
mentions len() at all.

**Every count here is of a list, and that is not arbitrary.** A str bound to a name is
a `constexpr std::string_view`, so counting one is a constant expression, and c++
allows a narrowing conversion whose value it can see fits - `[len(text)]` builds either
way and would demonstrate nothing. A list's count is a run's to supply.

python, mypy --strict and pylint accept every line, so what this catches is accepted
python generating c++ that will not compile.
"""


def main() -> None:
    """Put a count where the declared type is asked for exactly."""
    words = ["alpha", "beta"]
    print([len(words)])
    print({len(words)})
    counted = len(words)
    print([counted])
    print([len(words) + 1])


if __name__ == '__main__':
    main()
