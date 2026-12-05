# The markdown style fastidious's own documents are held to, used by .mdlrc and so by
# `mdl` wherever it is run from the repository root - tools/pre-commit.sh included.
#
# Everything mdl knows, with two rules adjusted to what this project already does
# elsewhere rather than to markdownlint's defaults.
all

# 120, the same limit pylint is given, .clang-format carries, and fastidious itself
# enforces on the python it reads. mdl defaults to 80, which no other file here obeys.
rule 'MD013', :line_length => 120, :tables => false

# An ordered list is written 1. 2. 3. and has to count correctly. mdl defaults to
# :one, where every item is written '1.' and the renderer does the counting - which
# reads worse as plain text, and these documents are read as text as often as rendered.
rule 'MD029', :style => :ordered

# A heading may ask a question. mdl's default list of trailing punctuation includes '?',
# which would refuse 'When Are Global Variables Acceptable?' - a heading that is a
# question and reads as one. A full stop, comma, colon or semicolon there is still the
# slip the rule is for.
rule 'MD026', :punctuation => '.,;:!'
