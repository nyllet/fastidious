"""Changing the list an optional parameter holds

python hands `drain` the caller's own list, so `numbers` is empty after the call, and
`None` where there is no list. The c++ that says both is a pointer:

    void drain(std::vector<int>* items) {
       while (items != nullptr && !items->empty()) {
          std::cout << fastidious::pop(*items) << '\\n';

    drain(&numbers);
    drain(nullptr);

A reference to a `std::optional` cannot: a `std::vector` passed as one is a converted
copy, which a non-const reference will not take and whose emptying the caller would
not see. So today the program is refused - see
tests/negative/datatypes/changing_a_list_through_an_optional_parameter.py, which this
replaces once it works.

**What it waits for is a second spelling of an optional**, used only for a parameter
whose container the body changes - one that is only read stays a
`const std::optional<T>&`, the same split a list already gets between `const&` and
`&`. Every place that writes an optional would then ask which spelling it has: the
truth test, `is None`, reaching the value, and passing `None` or a name as the
argument.
"""


def drain(items: list[int] | None) -> None:
    """Print and remove every item, last first"""
    while items:
        print(items.pop())


def main() -> None:
    """Drain a list, then nothing"""
    numbers = [1, 2, 3]
    drain(numbers)
    print(numbers)
    drain(None)


if __name__ == '__main__':
    main()
