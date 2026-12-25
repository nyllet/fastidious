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

#include "builtins.hpp"
#include "known_names.hpp"
#include <algorithm>
#include <array>
#include <string>
#include <string_view>

namespace {

   //what CallExpr::loweredBuiltinCall and its neighbours know how to write in c++.
   //'print', 'range' and 'open' are lowered by the statement that owns them instead
   constexpr std::array supported {
      std::string_view {"abs"},   std::string_view {"all"},       std::string_view {"any"},
      std::string_view {"chr"},   std::string_view {"enumerate"}, std::string_view {"float"},
      std::string_view {"int"},   std::string_view {"len"},       std::string_view {"max"},
      std::string_view {"min"},   std::string_view {"open"},      std::string_view {"ord"},
      std::string_view {"print"}, std::string_view {"range"},     std::string_view {"repr"},
      std::string_view {"round"}, std::string_view {"set"},       std::string_view {"sorted"},
      std::string_view {"str"},   std::string_view {"sum"},       std::string_view {"zip"}};

   //a stdlib name has to be recognised as a pair: 'remove' is os.remove and nothing
   //else, and a program declaring a 'remove' of its own is a different thing again
   //whether it is a function is recorded beside it: a function's name may only stand
   //in front of its arguments, where data may stand anywhere
   struct ModuleName {
      std::string_view module;
      std::string_view name;
      bool isAFunction {false};
   };
   constexpr std::array<ModuleName, 9> supportedFromModules {{{"collections.abc", "Callable", false},
                                                              {"collections.abc", "Iterator", false},
                                                              {"copy", "copy", true},
                                                              {"copy", "deepcopy", true},
                                                              {"os", "getenv", true},
                                                              {"os", "remove", true},
                                                              {"random", "choice", true},
                                                              {"sys", "argv", false},
                                                              {"sys", "exit", true}}};

}

bool isSupportedBuiltin(std::string_view name) {
   return std::ranges::find(supported, name) != supported.end();
}

bool isSupportedModuleName(std::string_view module, std::string_view name) {
   return std::ranges::any_of(supportedFromModules, [module, name](const ModuleName& known) {
      return known.module == module && known.name == name;
   });
}

bool isStandardLibraryModule(std::string_view module) {
   return python::builtins::is_builtin_module(module.substr(0, module.find('.')));
}

bool isSupportedModuleFunction(std::string_view module, std::string_view name) {
   return std::ranges::any_of(supportedFromModules, [module, name](const ModuleName& known) {
      return known.module == module && known.name == name && known.isAFunction;
   });
}

std::string keywordNamingNoKnownParameter(const std::string& keyword) {
   return "'" + keyword
        + "=' is a keyword argument, and fastidious cannot tell which parameter it names here. c++ has no keyword "
          "arguments, so it can only be passed in the position the function declares it in";
}

std::string functionUsedAsAValue(const std::string& name) {
   return "'" + name + "' is a function, which fastidious cannot use as a value. Call it: '" + name + "(...)'";
}

std::string lambdaWithNothingToTypeIt() {
   return "a lambda can only be a key, or an argument where the parameter is a Callable, so far";
}
