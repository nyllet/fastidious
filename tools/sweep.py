# fastidious - a transpiler from a subset of python to modern c++
# Copyright (C) 2026 Martin Nylin
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

"""Sweep small generated programs through python, fastidious and a c++ compiler.

Each program uses one expression or statement over variables of the common kinds -
every binary operator between every pair, the unary ones, the common builtins and
methods, and the statements that change a container - and is sorted by what became
of it:

    ok          accepted, compiled, and printed what python printed
    refused     fastidious refused it, which is an answer
    compile     accepted, and the c++ does not compile            a bug
    differs     compiled, and printed something else than python  maybe a bug
    pyraises    python raised, and the c++ ran anyway              maybe a bug

python's True and False are compared as the 1 and 0 c++ prints. A whole float in a
container, a dict view and a set's order differ on purpose or by nature, so a run
reports some of those as 'differs' however correct fastidious is.

One line of json per program goes to <out>/results.jsonl, which a later run reads to
carry on where an interrupted one stopped; delete it to start again. Every program
not ok or refused is kept under <out>/work/ to look at.

    python3 tools/sweep.py build_debug/fastidious /tmp/sweep

It runs one program at a time, and takes a few hours for the whole set.
"""

import argparse
import collections
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys

SETUP = {
    "i": "i = n + 1",
    "f": "f = 1.5 * n",
    "b": "b = n == 1",
    "s": 's = "ab" * n',
    "ls": 'ls = ["x", "y"]',
    "li": "li = [n, 2]",
    "lf": "lf = [1.5 * n, 2.0]",
    "t": 't = (n, "x")',
    "si": "si = {n, 2}",
    "ss": 'ss = {"x", "y"}',
    "d": 'd = {"x": n}',
}
OPERANDS = ["i", "f", "b", "s", "s[0]", "ls", "li", "lf", "t", "si", "ss", "d", "2", "2.5", '"z"', "True"]
LITERALS = {"2", "2.5", '"z"', "True"}
BINARY = ["+", "-", "*", "/", "**", "==", "!=", "<", "<=", ">", ">=", "in", "not in", "and", "or"]
UNARY = ["-", "not "]
CALLS = [
    "len({})", "str({})", "int({})", "float({})", "abs({})", "min({})", "max({})", "sum({})",
    "sorted({})", "round({})", "bool({})", "list({})", "set({})", "repr({})", "any({})", "all({})",
    "{}.upper()", "{}.lower()", "{}.strip()", "{}.split()", '", ".join({})', '{}.replace("a", "b")',
    '{}.find("b")', '{}.startswith("a")', '{}.count("a")', "{}.isdigit()", '{}.index("y")',
    "{}.keys()", "{}.values()", "{}.items()", '{}.get("x")', "{}.copy()",
]
STATEMENTS = [
    "{}.append(3)", '{}.append("z")', "{}.append(3.5)", "{}.extend([3])", "{}.insert(0, 3)",
    "{}.pop()", "{}.reverse()", "{}.sort()", "{}.remove(2)", "{}.clear()", "{}.add(3)",
    '{}.add("z")', "{}.discard(2)", '{}["y"] = 3', "{}[0] = 3", '{}[0] = "z"', '{}.update({{"y": 3}})',
    'del {}["x"]', "{} += [3]", "{} += 1", "{} -= 1", '{} += "z"', "{} *= 2",
]
KEPT = ("ok", "refused")


def program(lines: list[str], used: str) -> str:
    """A whole program: the variables 'used' reads, then the lines"""
    setup = [line for name, line in SETUP.items() if re.search(rf"\b{name}\b", used)]
    #'n' comes from the command line so that nothing is a constant; one nothing reads
    #is refused, so it is printed instead
    reads_n = any(re.search(r"\bn\b", line) for line in setup + lines)
    body = "\n".join("    " + line for line in setup + ([] if reads_n else ["print(n)"]) + lines)
    return (f'"""Probe"""\nimport sys\n\n\ndef main() -> None:\n    """Probe"""\n    n = len(sys.argv)\n'
            f"{body}\n\n\nif __name__ == '__main__':\n    main()\n")


def binary_cases() -> list[tuple[str, str, str]]:
    """Every binary operator between every pair of operands, printed and assigned"""
    retval = []
    for op in BINARY:
        for left in OPERANDS:
            for right in OPERANDS:
                if left in LITERALS and right in LITERALS:
                    continue
                expression = f"{left} {op} {right}"
                retval.append(("print", expression, program([f"print({expression})"], expression)))
                retval.append(("assign", expression, program([f"r = {expression}", "print(r)"], expression)))
    return retval


def cases() -> list[tuple[str, str, str]]:
    """Every (kind, expression, program) to try, in an order that does not change between runs"""
    retval = binary_cases()
    for operand in OPERANDS:
        if operand in LITERALS:
            continue
        for spec in ["", ":>6", ":.2f"]:
            line = f'print(f"<{{{operand}{spec}}}>")'
            retval.append(("fstring", line, program([line], operand)))
    for op in UNARY:
        for operand in OPERANDS:
            expression = f"{op}{operand}"
            retval.append(("print", expression, program([f"print({expression})"], expression)))
            retval.append(("assign", expression, program([f"r = {expression}", "print(r)"], expression)))
    for call in CALLS:
        for operand in OPERANDS:
            if operand in LITERALS:
                continue
            expression = call.format(operand)
            retval.append(("print", expression, program([f"print({expression})"], expression)))
            retval.append(("assign", expression, program([f"r = {expression}", "print(r)"], expression)))
    for statement in STATEMENTS:
        for operand in OPERANDS:
            if operand in LITERALS or operand == "s[0]":
                continue
            line = statement.format(operand)
            retval.append(("statement", line, program([line, f"print({operand})"], line)))
    return retval


def run(command: list[str], cwd: pathlib.Path) -> subprocess.CompletedProcess[str]:
    """Run a command, capturing everything"""
    return subprocess.run(command, cwd=cwd, capture_output=True, text=True, timeout=300, check=False)


def normalised(text: str) -> str:
    """python's output with its bools spelled as c++ prints them"""
    return re.sub(r"\bFalse\b", "0", re.sub(r"\bTrue\b", "1", text))


def classify(fastidious: pathlib.Path, compiler: str, folder: pathlib.Path, source: str) -> tuple[str, str]:
    """What became of one program, and the line that says why"""
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "probe.py").write_text(source, encoding="utf-8")
    python = run([sys.executable, "probe.py"], folder)
    transpiled = run([str(fastidious), "--skip-clang-format", "--output-dir", "out", "probe.py"], folder)
    if transpiled.returncode != 0:
        said = transpiled.stderr.strip().splitlines()
        return "refused", said[0] if said else "(no message)"
    #the flags the generated CMakeLists.txt compiles with, less the optimisation
    sources = sorted(str(p) for p in (folder / "out" / "src").glob("*.cpp"))
    built = run([compiler, "-std=c++26", "-Wall", "-Wextra", "-Wshadow", "-Werror", "-I", "out/include", "-o",
                 "probe", *sources], folder)
    if built.returncode != 0:
        errors = [line for line in built.stderr.splitlines() if "error" in line]
        return "compile", errors[0] if errors else built.stderr[:300]
    ran = run(["./probe"], folder)
    if python.returncode != 0:
        return "pyraises", python.stderr.strip().splitlines()[-1]
    if ran.returncode != 0 or ran.stdout != normalised(python.stdout):
        return "differs", f"python={normalised(python.stdout)!r} c++={ran.stdout!r} exit={ran.returncode}"
    return "ok", ""


def summarise(results: pathlib.Path) -> None:
    """How many of each, and every one that is not ok or refused"""
    every = [json.loads(line) for line in results.read_text(encoding="utf-8").splitlines()]
    print(dict(collections.Counter(entry["verdict"] for entry in every)))
    for entry in every:
        if entry["verdict"] not in KEPT:
            print(f"{entry['verdict']:9} {entry['expression']:28} {entry['detail'][:150]}")


def main() -> None:
    """Try every case not tried yet, then summarise"""
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("fastidious", type=pathlib.Path, help="the fastidious binary to sweep")
    parser.add_argument("out", type=pathlib.Path, help="where the results and the failing programs go")
    parser.add_argument("--compiler", default=os.environ.get("CXX", "g++"), help="the c++ compiler, $CXX or g++")
    arguments = parser.parse_args()
    fastidious = arguments.fastidious.resolve()
    arguments.out.mkdir(parents=True, exist_ok=True)
    results = arguments.out / "results.jsonl"
    done = set()
    if results.exists():
        done = {json.loads(line)["index"] for line in results.read_text(encoding="utf-8").splitlines()}
    every = cases()
    print(f"{len(every)} cases, {len(done)} done already", flush=True)
    with results.open("a", encoding="utf-8") as out:
        for index, (kind, expression, source) in enumerate(every):
            if index in done:
                continue
            folder = arguments.out / "work" / f"p{index}"
            verdict, detail = classify(fastidious, arguments.compiler, folder, source)
            out.write(json.dumps({"index": index, "kind": kind, "expression": expression, "verdict": verdict,
                                  "detail": detail}) + "\n")
            out.flush()
            if verdict in KEPT:
                shutil.rmtree(folder)
    summarise(results)


if __name__ == "__main__":
    main()
