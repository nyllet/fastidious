"""Coroutines awaited one after another, with nothing running beside them

An 'async def' becomes a coroutine answering a std::execution::task, an 'await' becomes
co_await, and asyncio.run in the main guard becomes the one wait in c++'s main on the
loop the program runs in.

Waiting for a c++ standard library that ships std::execution, which none does yet.
"""

import asyncio


class Counter:
    """Counts what it is told to"""

    def __init__(self) -> None:
        """Start at zero"""
        self.count = 0

    async def add(self, amount: int) -> int:
        """Add the amount, and answer the new count"""
        self.count += amount
        return self.count


async def doubled(value: int) -> int:
    """The value doubled"""
    return value * 2


async def summed(values: list[int]) -> int:
    """The sum of the values, each doubled first"""
    total = 0
    for value in values:
        total += await doubled(value)
    return total


async def main() -> None:
    """Await in a loop, in a condition and through a method"""
    print(await summed([1, 2, 3]))
    if await doubled(2) == 4:
        print("four")
    counter = Counter()
    await counter.add(3)
    print(await counter.add(4))


if __name__ == '__main__':
    asyncio.run(main())
