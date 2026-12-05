"""An environment variable that is not set

`os.getenv` answers `None` when the variable is missing, and c++'s answers a null
pointer - so fastidious types it `str | None` and generates a `std::optional`, which
has to be checked before it is read. That check is what `MISSING is None` is doing
below. Streaming the raw pointer instead is undefined behaviour the moment the variable
is absent.

**A missing variable is ordinary rather than exotic.** `USER` is a BSD convention and
`LOGNAME` a System V one, so a machine may set either, both or neither - illumos sets
`LOGNAME` and not `USER` - and a container or a cron job often sets none of them.

The variable read here is one no machine sets, so both languages answer the same thing
everywhere. `getenv(name, fallback)` is the other half: it always answers a str.

**The name may be held in a name**, which is what `BY_NAME` is for: python puts a str
there as readily as a literal, so the runtime header has to take one. A `const char*`
parameter would meet `getenv(key)` with *no matching function for call to
getenv(std::string&, ...)*, which is about a type the author never wrote. A literal
converts to a std::string on the way in, so taking the wider type costs the other
spelling nothing.
"""

from os import getenv

NAME = "FASTIDIOUS_NO_SUCH_VARIABLE"
MISSING = getenv("FASTIDIOUS_NO_SUCH_VARIABLE")
FALLBACK = getenv("FASTIDIOUS_NO_SUCH_VARIABLE", "stranger")
BY_NAME = getenv(NAME, "also stranger")

if __name__ == '__main__':
    if MISSING is None:
        print('nothing in the environment')
    else:
        print(MISSING)
    print(FALLBACK)
    print(BY_NAME)
