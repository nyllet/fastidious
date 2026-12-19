/*
 * fastidious - a transpiler from a subset of python to modern c++
 * Copyright (C) 2026 Martin Nylin
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <string>
#include <string_view>

/**
 * Whether fastidious has a c++ meaning for a python builtin of this name.
 *
 * A name python owns and fastidious does not lower reaches the generated source
 * untouched, where it is a name c++ never heard of - so this is what says which ones
 * may travel. Most are lowered by CallExpr; `print`, `range` and `open` are lowered by
 * the statement that owns them, which is why they are named here rather than there.
 */
bool isSupportedBuiltin(std::string_view name);

/** Said of a keyword argument to a function whose parameter names were never recorded. */
std::string keywordNamingNoKnownParameter(const std::string& keyword);

/** Said of a function's name standing where nothing takes a function. */
std::string functionUsedAsAValue(const std::string& name);

/** Said of a lambda standing where nothing says what its parameters are. */
std::string lambdaWithNothingToTypeIt();

/**
 * Whether fastidious has a c++ meaning for this name out of this stdlib module.
 *
 * The module is python's - `os`, `sys`, `random` - and the name is what was imported
 * from it or reached through it. Everything else from a stdlib module is refused
 * rather than written out as it stands.
 */
bool isSupportedModuleName(std::string_view module, std::string_view name);

/** Whether this module, or the package it is in, is python's own: 'collections.abc' is. */
bool isStandardLibraryModule(std::string_view module);
bool isSupportedModuleFunction(std::string_view module, std::string_view name);
