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

#include "dict_entry.hpp"
#include "ast/expression_node.hpp"
#include <memory>
#include <utility>

namespace ir {

   DictEntry::DictEntry(std::unique_ptr<ir::ExpressionNode> key_, std::unique_ptr<ir::ExpressionNode> value_)
      : key(std::move(key_)), value(std::move(value_)) {
   }
}

std::unique_ptr<ir::DictEntry> DictEntry::cloneAsIr() const {
   //a dict stores both halves of an entry, and a view stores nothing
   return std::make_unique<ir::DictEntry>(loweredAsAnOwnedString(*key), loweredAsAnOwnedString(*value));
}

namespace ir {
   const ExpressionNode* DictEntry::getKey() const {
      return key.get();
   }

   const ExpressionNode* DictEntry::getValue() const {
      return value.get();
   }
}
