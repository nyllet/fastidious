"""Indenting with a tab

**python accepts this** - a tab is legal indentation there, and mixing tabs with spaces
is what it refuses. fastidious refuses the tab itself:

    Tabs are not permitted. Please use spaces instead

**PEP 8 says the same**: "Spaces are the preferred indentation method", and tabs only
for code that is already indented with tabs. A transpiler has no such legacy to keep.

Refusing it in the lexer rather than later is what makes the message about the tab; the
indent machinery would otherwise have counted it as some number of columns and
complained about the indentation instead.
"""
def main() -> None:
	"""Indented with a tab"""
	print("this line begins with a tab")


if __name__ == "__main__":
    main()
