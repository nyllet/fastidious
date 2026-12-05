# Setting up a build environment

fastidious is developed and tested on Linux. It also builds on macOS, but
nobody has run the test suite there yet. The instructions for other systems are
a starting point rather than a recipe that is known to work.

## Building fastidious

### Requirements

- **CMake 4.3.4** or later
- **A C++26 compiler**: g++ 14 or later, or clang++ 19 or later
- **make**, which CMake uses as its default build tool
- **bison 3.8.2** or later
- **flex 2.6.4** or later
- **Python 3.14.4** or later
- **stdlib-list**, a Python package. It must be a release that knows your
  version of Python: 0.12.0 works with Python 3.14.
- **Boost headers**, for building generated programs that use a `dict`.
  Boost.MultiIndex is header-only, so there is nothing to link. fastidious only
  writes `find_package(Boost)` into the generated `CMakeLists.txt` when the
  program uses a dict, so you can skip Boost if you never use one.

Three things are worth knowing before you start:

- What fastidious treats as a builtin function, exception or module is read
  from the Python interpreter that CMake finds when it configures the build.
  If you have several versions of Python installed, CMake's choice matters.
- A generated project asks for the same CMake version that fastidious was
  built with. So build the generated C++ on a machine with that version of
  CMake or later.
- Doxygen is optional. In a Debug build, fastidious generates documentation
  for its runtime headers if `doxygen` is on `PATH` and a `Doxyfile` exists.
  Otherwise it skips this step without failing.

### Debian and Ubuntu

The CMake and Python versions above are newer than many distributions ship.
Debian 14 "forky" and Ubuntu 26.04 have recent enough versions; older releases
do not.

```sh
sudo apt-get install bison cmake flex g++ libboost-dev make python3 \
    python3-stdlib-list
```

If your distribution's `python3-stdlib-list` is older than its Python, install
stdlib-list with pip in a virtual environment instead, as described for macOS
below. Creating a virtual environment needs the `python3-venv` package.

### macOS

macOS is built in CI but not tested; see
[CONTRIBUTING.md](../CONTRIBUTING.md#supported-platforms). The compiler and
`make` come from Apple's command line tools. Everything else comes from
[Homebrew](https://brew.sh):

```sh
xcode-select --install
brew install bison boost cmake flex python@3.14
```

macOS ships its own bison 2.3, which is far too old. Homebrew does not put its
bison and flex on `PATH`, to avoid shadowing the system copies, so add them
yourself (in your shell profile, to make it permanent):

```sh
export PATH="$(brew --prefix bison)/bin:$(brew --prefix flex)/bin:$PATH"
```

Homebrew's Python does not let `pip` install packages into it directly, so
install stdlib-list in a virtual environment. CMake picks up the Python of an
active virtual environment, so activate it before configuring:

```sh
python3.14 -m venv ~/.venvs/fastidious
. ~/.venvs/fastidious/bin/activate
pip install stdlib-list
```

### FreeBSD

This is untested. Install Python 3.14 and the build tools, then
install stdlib-list in a virtual environment as on macOS:

```sh
pkg install bash bison boost-libs cmake flex python314
```

The base system's clang++ is used as the compiler. If it is older than 19,
install a newer `llvm` package.

## Development tools

These are needed for the scripts in `tools/` that test fastidious, not for
building it. See [CONTRIBUTING.md](../CONTRIBUTING.md#before-you-push) for what
each script does.

- **bash 4** or later
- **git**
- **clang-format**, **clang-tidy** and **cppcheck**
- **mypy** and **pylint**
- **pyflakes**, optional. Debian names the command `pyflakes3`; the scripts
  accept either name, and skip it when neither is there - pylint reports the
  same unused import, undefined name and unused variable.
- **valgrind**, optional. `tools/pre-commit.sh` runs fastidious under it
  when it is installed, and warns and carries on when it is not.
- **`timeout`**, used by `tools/status.sh`. FreeBSD and Linux have it; macOS
  does not ship it, so coreutils is needed there. Nothing else in the scripts
  needs the GNU spelling of a tool: `stat` is tried both ways and `find` is
  given only what POSIX defines.
- **Both g++ and clang++**, for `tools/pre-push.sh`, which builds with every
  version of each it finds and requires at least one of both
- **gcov** (part of gcc) or **llvm-profdata** and **llvm-cov**, for
  `tools/coverage.sh`
- **shellcheck**, optional, for the shell scripts. `tools/pre-commit.sh` parses
  every `*.sh` with `bash -n` whatever happens - including itself - and runs
  shellcheck over them as well when it is installed.
- **mdl**, optional, for the Markdown. `tools/pre-commit.sh` runs it over every
  `*.md` in the tree when it is installed, and warns and carries on when it is
  not. The style is `.mdl_style.rb`, named by `.mdlrc`, so `mdl <file>` run by
  hand from the top of the tree asks exactly what the gate asks.
- **vulture**, optional, for the test programs. `tools/pre-commit.sh` reads the
  three directories that must pass - `tests/regression`, `tests/deviations` and
  `tests/extensions` - for code nothing reaches, and warns and carries on when
  it is not installed. `tests/negative` and `tests/backlog` are left out on
  purpose: a refused program is full of names nothing reads, which is the point
  of it, and a backlog entry does not work yet.

On Debian and Ubuntu:

```sh
sudo apt-get install clang clang-format clang-tidy cppcheck git llvm mypy \
    markdownlint pyflakes3 pylint shellcheck valgrind vulture
```

On macOS, valgrind does not run, so `tools/pre-commit.sh` skips it. The scripts
need a newer bash and the GNU tools first on `PATH`:

```sh
brew install bash coreutils findutils
export PATH="$(brew --prefix coreutils)/libexec/gnubin:$PATH"
export PATH="$(brew --prefix findutils)/libexec/gnubin:$PATH"
```
