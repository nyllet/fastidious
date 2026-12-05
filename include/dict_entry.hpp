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

#include "ast/expression_node.hpp"

namespace ir {
   class DictEntry {
   public:
      DictEntry(std::unique_ptr<ir::ExpressionNode>, std::unique_ptr<ir::ExpressionNode>);
      const ExpressionNode* getKey() const;
      const ExpressionNode* getValue() const;

   private:
      std::unique_ptr<ir::ExpressionNode> key;
      std::unique_ptr<ir::ExpressionNode> value;
   };
}

class DictEntry {
public:
   std::unique_ptr<ir::DictEntry> cloneAsIr() const;
   const ExpressionNode* getKey() const {
      return key.get();
   }
   const ExpressionNode* getValue() const {
      return value.get();
   }
   std::unique_ptr<ExpressionNode> key;
   std::unique_ptr<ExpressionNode> value;
};
