"""`k in d`, `k not in d` and `del d[k]`

`in` asks one question in python and c++ answers it four different ways, all of them
one expression since c++23:

    key in a_dict      d.contains(key)
    value in a_set     s.contains(value)
    text in a_str      t.contains(text)
    value in a_list    std::ranges::contains(v, value)

`not in` is one operator in python rather than a negated `in`, and becomes the same
call with a `!` in front.

A **string** searched for in a list of strings is wrapped: `std::ranges::contains(v,
std::string("a"))`, because a bare `"a"` is a `const char[2]` and the algorithm will
not compare that against a `std::string`. A list of ints needs no such wrapping, which
is why both are searched here. Asking it of anything else - an int, say - is refused,
since
there is no expression to write; see
tests/negative/datatypes/membership_of_something_that_is_not_a_container.py.

`del d[key]` becomes `d.erase(key)`, which **raises when the key is absent**, as
python's `del` does. `fastidious::dict::erase` throws rather than quietly doing
nothing, which is what the underlying container would have done.

**Deleting keeps the order of everything that remains.** That is the clearest thing
Boost.MultiIndex buys: erasing through the sequenced index is O(1) and the remaining
entries keep their positions, which a plain vector could not manage without a shift.

Note where the `del` is written: in a helper rather than in `main()`. The reason is
about the generated c++ rather than about python, and is spelled out in `deleting`'s
own docstring.

`del` on anything
 but a dict entry is refused. A bare `del x`, and `del obj.attr`, are
refused **permanently** - a c++ variable lives until its block ends and an attribute is
part of what the class is, so there is nothing to remove either way; see
tests/negative/keywords/del_of_a_variable.py and
tests/negative/attributes/deleting_an_instance_attribute.py. `del v[i]` on
a list is a different matter and is *meant* to work, in
tests/backlog/data_types/del_of_a_list_element.py.
"""


def report(what: str, present: bool) -> None:
    """Say whether something was found, without printing the bool itself"""
    if present:
        print(what + ": yes")
    else:
        print(what + ": no")


def deleting() -> None:
    """Build a dict and remove an entry from it.

    Not written in main() because cppcheck reports `Unhandled exception thrown in
    function that is an entry point [throwInEntryPoint]` for anything that can throw
    and is called straight from main, and erase raises when the key is absent. What
    main should do about an exception instead is in
    tests/regression/files/with_open.py.
    """
    ages: dict[str, int] = {"zebra": 5, "apple": 3, "mango": 9}
    report("apple in ages", "apple" in ages)
    report("pear in ages", "pear" in ages)
    report("pear not in ages", "pear" not in ages)

    del ages["apple"]
    print(ages)
    report("apple in ages after del", "apple" in ages)
    print(len(ages))


def main() -> None:
    """Ask what is in what, then remove something"""
    letters: set[str] = {"a", "b"}
    report("a in letters", "a" in letters)
    report("z in letters", "z" in letters)

    words: list[str] = ["alpha", "beta"]
    report("alpha in words", "alpha" in words)
    report("gamma in words", "gamma" in words)

    numbers: list[int] = [1, 2, 3]
    report("2 in numbers", 2 in numbers)
    report("9 in numbers", 9 in numbers)
    report("9 not in numbers", 9 not in numbers)

    greeting: str = "hello world"
    report("world in greeting", "world" in greeting)
    report("planet in greeting", "planet" in greeting)

    deleting()


if __name__ == '__main__':
    main()
