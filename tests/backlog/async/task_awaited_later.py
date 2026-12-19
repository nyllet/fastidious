"""A task started early and awaited later

asyncio.create_task starts a coroutine running beside the one that made it, and an
await later collects what it answered. In std::execution that is spawning into a scope
and joining it.

Waiting for a c++ standard library that ships std::execution, which none does yet.
"""

import asyncio


async def announced(message: str) -> str:
    """Print the message once the loop gets to it, and answer it with a mark"""
    await asyncio.sleep(0)
    print(message)
    return message + "!"


async def main() -> None:
    """Start a task, do something else, then wait for it"""
    task = asyncio.create_task(announced("from the task"))
    print("before")
    await asyncio.sleep(0)
    print("after")
    print(await task)


if __name__ == '__main__':
    asyncio.run(main())
