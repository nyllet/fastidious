"""Coroutines that run beside each other, through asyncio.gather

Each one hands the loop back at every 'await asyncio.sleep(0)', so their prints
interleave in the order the loop runs them - first in, first out, in asyncio and in a
std::execution run_loop alike. gather becomes when_all, answering what each one
answered.

Waiting for a c++ standard library that ships std::execution, which none does yet.
"""

import asyncio


async def counted(name: str, times: int) -> int:
    """Print the name and a count, handing the loop back after each"""
    for count in range(times):
        print(name, count)
        await asyncio.sleep(0)
    return times


async def main() -> None:
    """Run two counts beside each other"""
    counts = await asyncio.gather(counted("a", 3), counted("b", 2))
    print(counts[0] + counts[1])


if __name__ == '__main__':
    asyncio.run(main())
