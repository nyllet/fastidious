"""Read a constant that another module declares

A module level name is a constant, and one another module may import. c++ needs it in
the header for that, so an imported module's constants are **defined** there rather
than in its source - `inline`, which gives one definition however many files include
it, and `constexpr` where the value is written out and the type can hold one, `const`
otherwise. A constant of the root module stays in the source, nothing including it.

Reading the constant from inside the module that declares it has to keep working too,
which is what `capped` is here for: the module's own source includes its own header.

**Which file a constant lands in is the whole subject, and printing it says nothing
about that** - the value reads the same wherever it was defined. `main.expected-cpp`
pins all four generated files at once, so it is what shows `inline constexpr LIMIT` and
`inline constexpr std::string_view LABEL` standing in `include/thresholds.hpp` and not
in `src/thresholds.cpp`.
"""

from thresholds import capped
from thresholds import LABEL
from thresholds import LIMIT

if __name__ == '__main__':
    print(LIMIT)
    print(LABEL)
    print(capped(10))
    print(capped(3))
