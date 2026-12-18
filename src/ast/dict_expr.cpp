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

#include <algorithm>
#include "ast/dict_expr.hpp"
#include "builtin_types.hpp"
#include "code_generating_visitor.hpp"
#include "dict_entry.hpp"
#include "semantic_validator.hpp"
#include "type_inference_visitor.hpp"
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ir {
   void DictExpr::accept(CodeGeneratingVisitor* cv) const {
      cv->visit(this);
   }
}

void DictExpr::accept(SemanticValidator* sv) const {
   sv->visit(this);
}

void DictExpr::accept(TypeInferenceVisitor* tiv) const {
   tiv->visit(this);
}

namespace ir {
   void DictExpr::append(std::unique_ptr<ir::DictEntry> de) {
      elements_.push_back(std::move(de));
   }
}

std::unique_ptr<ir::ExpressionNode> DictExpr::cloneAsIr() const {
   //a declaration outranks the entries: 'rates: dict[str, float] = {"a": 1}' is a dict
   //of float to python, where the entry on its own says int - and the two spellings are
   //different c++ types, so the declaration would not take the value
   const bool asked = declaredType_.is(BuiltinType::Dict) && declaredType_.getParameters().size() == 2;
   std::unique_ptr<ir::DictExpr> res = std::make_unique<ir::DictExpr>(asked ? declaredType_ : getType());
   for (const auto& i : *elements_) {
      res->append(i->cloneAsIr());
   }
   return res;
}

void DictExpr::noteDeclaredType(const Type& declared) const {
   declaredType_ = declared;
}

namespace ir {
   std::set<std::string> DictExpr::getSourceIncludes() const {
      //a key or a value is an arbitrary expression and may need a header of its own -
      //'{"k": text.strip()}' reaches fastidious::strip, which lives in str.hpp, and
      //nothing else in such a program names it. dict.hpp pulls format.hpp in after it,
      //so a dict that was only ever printed would hide the gap rather than show it
      //the spelled type is what the elements are stored AS: a list of str literals
      //is a std::vector<std::string>, and nothing else in such a program names one
      std::set<std::string> retval = getType().getSourceIncludes();
      for (const auto& entry : elements_) {
         for (const ExpressionNode* side : {entry->getKey(), entry->getValue()}) {
            if (side != nullptr) {
               const std::set<std::string> tmp = side->getSourceIncludes();
               retval.insert(tmp.begin(), tmp.end());
            }
         }
      }
      return retval;
   }

   bool DictExpr::isUsingCommandLineArguments() const {
      return std::ranges::any_of(elements_, [](const auto& entry) {
         const ExpressionNode* const key = entry->getKey();
         const ExpressionNode* const value = entry->getValue();
         return (key != nullptr && key->isUsingCommandLineArguments())
             || (value != nullptr && value->isUsingCommandLineArguments());
      });
   }
}

namespace {

   /**
    * What a dict literal holds, its keys and values each widened as python widens
    * them. An empty dict, or one whose entries are not understood, says nothing.
    */
   template <typename Entries> Type dictTypeOf(const Entries& entries) {
      Type key;
      Type value;
      for (const auto& entry : entries) {
         const Type keyHeld = entry->getKey()->getType();
         const Type valueHeld = entry->getValue()->getType();
         if (!keyHeld.is(BuiltinType::Unknown) && !valueHeld.is(BuiltinType::Unknown)) {
            key = Type::widened(key, keyHeld);
            value = Type::widened(value, valueHeld);
         }
      }
      return key.is(BuiltinType::Unknown) ? Type(BuiltinType::Dict) : Type::dictOf(key, value);
   }

}

namespace ir {

   DictExpr::DictExpr(Type held) : held_(std::move(held)) {
   }

   Type DictExpr::getType() const {
      return held_;
   }
}

Type DictExpr::getType() const {
   return elements_ == nullptr ? Type(BuiltinType::Dict) : dictTypeOf(*elements_);
}

namespace ir {
   const std::vector<std::unique_ptr<ir::DictEntry>>& DictExpr::getElements() const {
      return elements_;
   }
}

const DictEntryList* DictExpr::getElements() const {
   return elements_.get();
}
