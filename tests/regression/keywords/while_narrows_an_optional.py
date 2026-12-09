"""A while condition proves an optional holds a value, as an if does

    while queue:                  while (queue.has_value() && !queue.value().empty()) {
        print(queue.pop())          std::cout << fastidious::pop(queue.value())

Every turn of the body begins with the condition holding, so the body may use what
the optional holds exactly as an if's branch may. The proof ends with the loop.

A name given another value in the body has lost the proof from there on - see
tests/negative/datatypes/a_check_and_then_another_value.py.
"""


def main() -> None:
    """Drain a queue that may be None, then one that is"""
    queue: list[int] | None = [1, 2, 3]
    while queue:
        print(queue.pop())
    empty: list[int] | None = None
    while empty:
        print(empty.pop())
    print("drained")


if __name__ == '__main__':
    main()
