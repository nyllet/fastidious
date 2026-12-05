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

#include "ast/fastidious_abstract_syntax_node.hpp"

//These destructors exist only to be a key function. A polymorphic class whose virtual
//methods are all defined inline has no single translation unit that owns its vtable, so
//every one that uses the class emits a copy - which is what clang's -Wweak-vtables says.
//Defining one virtual method out of line settles where the vtable lives, and the
//destructor is the conventional choice because every polymorphic class has one.

namespace ir {
   CppAbstractSyntaxNode::~CppAbstractSyntaxNode() = default;
}

FastidiousAbstractSyntaxNode::~FastidiousAbstractSyntaxNode() = default;
