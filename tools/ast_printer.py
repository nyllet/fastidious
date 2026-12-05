#!/usr/bin/env python3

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


"""Print the python ast of a file, as python itself sees it.

A debugging aid for comparing fastidious's own parse against CPython's.
"""

import ast
import sys
from pathlib import Path


class ASTPrinter(ast.NodeVisitor):
    """Walks an ast and prints each node, indented by its depth."""

    def __init__(self) -> None:
        self.indent = 0

    def generic_visit(self, node: ast.AST) -> None:
        prefix = "    " * self.indent

        # Collect basic node attributes
        fields = []
        for field_name, value in ast.iter_fields(node):
            if isinstance(value, ast.AST):
                fields.append(f"{field_name}=<{type(value).__name__}>")
            elif isinstance(value, list):
                fields.append(f"{field_name}=list[{len(value)}]")
            else:
                fields.append(f"{field_name}={value!r}")

        location = ""
        # only the statement and expression nodes carry a position
        if isinstance(node, (ast.stmt, ast.expr)):
            location = (
                f" @ line={node.lineno}, col={node.col_offset}"
            )

        print(
            f"{prefix}{type(node).__name__}"
            f"{location}: "
            f"{', '.join(fields)}"
        )

        self.indent += 1
        super().generic_visit(node)
        self.indent -= 1


def main() -> None:
    """Print the ast of the file named on the command line."""
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <python_file>")
        sys.exit(1)

    source_path = Path(sys.argv[1])

    try:
        source = source_path.read_text(encoding="utf-8")

        tree = ast.parse(
            source,
            filename=str(source_path)
        )

        ASTPrinter().visit(tree)

    except FileNotFoundError:
        print(f"Error: file not found: {source_path}")
        sys.exit(1)

    except SyntaxError as e:
        print(
            f"Syntax error in {e.filename}:"
            f"{e.lineno}:{e.offset}\n"
            f"{e.msg}"
        )
        sys.exit(1)


if __name__ == "__main__":
    main()
