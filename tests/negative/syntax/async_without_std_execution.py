"""Verify that async says what it is waiting for

An 'async def' is ordinary python. Its c++ is to be written with c++26's
std::execution, which no c++ standard library ships yet, so the diagnostic names that
rather than the program. tests/backlog/async holds the programs it is to run.

The expected diagnostic is checked in beside this file.
"""

import asyncio


async def main() -> None:
    """Hand the loop back once"""
    await asyncio.sleep(0)


if __name__ == '__main__':
    asyncio.run(main())
