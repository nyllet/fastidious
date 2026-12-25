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

#include <iterator>
#include <algorithm>
#include <cstdio>
#include "builtins.hpp"
#include "code_generating_visitor.hpp"
#include "diagnostic_colour.hpp"
#include "ast/fast_module_node.hpp"
#include "ast/import_statement.hpp"
#include "ast/statement_list.hpp"
#include "driver.hpp"
#include "lowering_pass.hpp"
#include "semantic_validator.hpp"
#include "source_check.hpp"
#include "symbol.hpp"
#include "symbol_table.hpp"
#include "type_inference_visitor.hpp"
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include "cmake_version.hpp"
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

void yyset_debug(int _bdebug);
void yyset_in(FILE* _in_str);

namespace {
   std::string getFilenameWithoutSuffix(const std::filesystem::path& filePath) {
      // Get the filename with suffix (e.g., "minimal.py")
      std::string filename = filePath.filename().native();

      // Find the position of the last dot
      const size_t dotPos = filename.find_last_of('.');

      // If a dot is found and it's not the first character, remove the suffix
      if (dotPos != std::string::npos && dotPos > 0) {
         return filename.substr(0, dotPos);
      }

      // If no dot is found or it's the first character, return the filename as-is
      return filename;
   }

   void close_file(FILE* file, const std::string& filename) {
      if (file != nullptr) {
         // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
         if (std::fclose(file) != 0) {
            std::cerr << "Failed to close file: " << filename << '\n';
         }
      }
   }

   std::unique_ptr<FILE, std::function<void(FILE*)>> open_file(const std::string& filename, const char* mode) {
      // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
      FILE* file = std::fopen(filename.c_str(), mode);
      if (file == nullptr) {
         return nullptr;
      }

      // Define the lambda with the correct signature
      auto deleter = [filename](FILE* f) { close_file(f, filename); };

      // Return the unique_ptr with std::function as the deleter
      return {file, deleter};
   }

}  // namespace

namespace {

   /**
    * @brief What --help prints.
    *
    * On **stdout**, because it is what was asked for rather than a complaint about the
    * command line. The usage line printed when there are no arguments at all goes to
    * stderr with a non-zero exit, which is a different thing: that one is an error, and
    * tools/coverage.sh checks it is.
    */
   void writeHelp(const char* program) {
      std::cout << "usage: " << program
                << " [--output-dir DIR] <file.py>\n"
                   "\n"
                   "fastidious transpiles a restricted subset of python to modern c++. It does not\n"
                   "run your program: it writes a c++ project, which you then build.\n"
                   "\n"
                   "  --output-dir DIR   where to write the project. Without it, a new directory is\n"
                   "                     made under the system temporary directory, named\n"
                   "                     fastidious_<seconds since the epoch>, and nothing says where.\n"
                   "  --skip-clang-format\n"
                   "                     write the c++ as it is generated, without handing each file to\n"
                   "                     clang-format. The output is the same program, laid out less\n"
                   "                     readably; use it where clang-format is not installed.\n"
                   "  --help             this text\n"
                   "  --version          the version and nothing else\n"
                   "\n"
                   "A module the file imports is transpiled too, and a class becomes a header of its\n"
                   "own, so one file in may be several out. Build the result with cmake:\n"
                   "\n"
                   "  "
                << program << " --output-dir out hello.py && cmake -S out -B out/build && cmake --build out/build\n";
   }

   /**
    * @brief The answer to '--help' or '--version', when one of them was asked for.
    *
    * Asked before anything is read as a filename: the input file is argv[argc - 1], so
    * '--version' on its own would otherwise be reported as a file that does not exist.
    * Both answer on stdout and exit 0, being a question rather than a mistake.
    */
   std::optional<int> answerQuery(int argc, char** argv) {
      for (int i = 1; i < argc; ++i) {
         const std::string argument(argv[i]);
         if (argument == "--help" || argument == "-h") {
            writeHelp(argv[0]);
            return 0;
         }
         if (argument == "--version") {
            std::cout << "fastidious " << fastidious_version << '\n';
            return 0;
         }
      }
      return std::nullopt;
   }

   /** Whether '--skip-clang-format' was given, so the written files are left alone. */
   bool formatsTheOutput(int argc, char** argv) {
      for (int i = 1; i < argc; i++) {
         if (std::string(argv[i]) == std::string("--skip-clang-format")) {
            return false;
         }
      }
      return true;
   }

   /** The directory '--output-dir' names, or empty when it is not given. */
   std::string outputDirectory(int argc, char** argv) {
      std::string chosen;
      for (int i = 1; i < argc; i++) {
         //argv[argc] is a null pointer, so the bound matters: today the last argument is
         //always taken as the input file and has to exist, which keeps '--output-dir'
         //from being last - but that is an accident of the order, not a guarantee
         if (std::string(argv[i]) == std::string("--output-dir") && i + 1 < argc) {
            chosen = argv[i + 1];
         }
      }
      return chosen;
   }

   /** One parsed module, held until code generation has finished with it. */
   struct ParsedModule {
      std::filesystem::path path;
      std::string name;
      SymbolTable* symbols {nullptr};
      const FastModuleNode* fast {nullptr};
      bool isRoot {false};
   };

   /** The parsed modules, and the tables and drivers their ir points into. */
   struct ParsedProject {
      std::vector<std::unique_ptr<SymbolTable>> symbolTables;
      std::vector<std::unique_ptr<Driver>> drivers;
      std::vector<ParsedModule> modules;
   };

   /**
    * @brief Gives an imported name the type it has where it was declared.
    *
    * The grammar inserts the name as it parses the import, which is before the module
    * it came from has been read, so the symbol starts with no type at all. Without
    * this a container holding one is spelled `std::vector<auto>`.
    */
   void resolveImportedSymbols(const ParsedModule& module, const std::map<std::string, const ParsedModule*>& byName) {
      const StatementList* const statements = module.fast->getStatements();
      if (statements == nullptr) {
         return;
      }
      for (const auto& statement : statements->getStatements()) {
         const auto* const imported = dynamic_cast<const ImportStatement*>(statement.get());
         if (imported == nullptr) {
            continue;
         }
         const auto exporter = byName.find(imported->getModuleName());
         if (exporter == byName.end()) {
            continue;   //a stdlib module, which has no symbol table of ours to ask
         }
         if (imported->getImportedName().empty()) {
            module.symbols->importClassesOf(*exporter->second->symbols);
            continue;
         }
         const Symbol* const declared = exporter->second->symbols->lookupInThisScope(imported->getImportedName());
         Symbol* const here = module.symbols->lookupInThisScope(imported->getImportedName());
         if (declared != nullptr && here != nullptr) {
            here->setType(declared->getType());
         }
         if (const SymbolTable* const body = exporter->second->symbols->findClass(imported->getImportedName());
             body != nullptr) {
            module.symbols->importClass(body);
         }
      }
   }

   /**
    * @brief The modules in the order they must be checked: imports before importers.
    *
    * A cycle is broken wherever it is first re-entered, which is all that can be done:
    * two modules importing each other have no order that puts both first.
    */
   std::vector<ParsedModule> dependencyOrder(const std::vector<ParsedModule>& parsed,
                                             const std::map<std::string, const ParsedModule*>& byName) {
      std::vector<ParsedModule> ordered;
      std::set<std::string> placed;
      std::set<std::string> onThePath;
      const std::function<void(const ParsedModule&)> visit = [&](const ParsedModule& module) {
         if (placed.contains(module.name) || !onThePath.insert(module.name).second) {
            return;
         }
         for (const std::string& imported : module.fast->getImportedModules()) {
            if (const auto found = byName.find(imported); found != byName.end()) {
               visit(*found->second);
            }
         }
         onThePath.erase(module.name);
         if (placed.insert(module.name).second) {
            ordered.push_back(module);
         }
      };
      for (const ParsedModule& module : parsed) {
         visit(module);
      }
      return ordered;
   }

   /**
    * @brief Runs the two checking passes over one module. False when either reported.
    *
    * They run in this order because TypeInferenceVisitor asks questions SemanticValidator
    * cannot: a check needing a symbol's type belongs in the second, which is what gives
    * an unannotated assignment its type in the first place.
    */
   bool modulePassesTheChecks(const FastModuleNode& fast, SymbolTable* symbols, const std::string& path) {
      SemanticValidator sv(symbols, path);
      fast.accept(&sv);
      if (sv.has_errors()) {
         return false;
      }
      TypeInferenceVisitor tiv(symbols);
      fast.accept(&tiv);
      return !tiv.has_errors();
   }

   /** Adds whatever this module imports and is part of the project to the worklist. */
   void queueImports(const FastModuleNode& fast, const std::filesystem::path& source_dir,
                     std::vector<std::filesystem::path>& pending) {
      for (const std::string& imported : fast.getImportedModules()) {
         const std::filesystem::path importedFile(source_dir / (imported + ".py"));
         if (std::filesystem::exists(importedFile)) {
            pending.push_back(importedFile);
         }
      }
   }

   /**
    * @brief What is wrong with the name given as the file to transpile, or nothing.
    *
    * The file is the **last** argument, so an option written there is read as its name.
    * Saying that beats reporting a missing file the author never asked for.
    */
   std::string inputFileProblem(const std::string& name) {
      if (name.starts_with("--")) {
         return "the file to transpile comes last, after the options: '" + name + "' is an option";
      }
      if (!std::filesystem::exists(name)) {
         return name + " does not exist";
      }
      if (std::filesystem::is_directory(name)) {
         return name
              + " is a directory. Give fastidious the python file with main() in it: the files it imports "
                "are found from there";
      }
      const std::string moduleName(getFilenameWithoutSuffix(name));
      if (python::builtins::is_builtin_module(moduleName)) {
         return "Illegal module name: '" + moduleName + "'. Redefinition of stdlib modules not permitted.";
      }
      return {};
   }

   /**
    * @brief Parses the file given and everything it imports, in whatever order they arrive.
    *
    * Answers the exit code to stop on, or nothing when every module parsed.
    */
   std::optional<int> parseEveryModule(const std::filesystem::path& start, const std::string& main_file_name,
                                       int debug_level, ParsedProject& into) {
      const std::filesystem::path source_dir(start.parent_path());
      std::set<std::string> transpiled;
      std::vector<std::filesystem::path> pending {start};
      while (!pending.empty()) {
         const std::filesystem::path current(pending.back());
         pending.pop_back();
         const std::string module_name(getFilenameWithoutSuffix(current));
         if (!transpiled.insert(module_name).second) {
            continue; //already done, and a cycle must not spin forever
         }

         //read in binary, so that what is checked is the bytes and not what a text
         //stream makes of them. A file that cannot be opened reads as empty here, and
         //the open below is what reports it
         std::ifstream stream(current, std::ios::binary);
         const std::string bytes((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
         if (isUnreadable(current.native(), bytes)) {
            return 1;
         }
         auto input = open_file(current.native(), "re");
         if (input == nullptr) {
            std::cerr << "Failed to open file: " << current << '\n';
            return 1;
         }
         yyset_in(input.get());
         into.symbolTables.push_back(std::make_unique<SymbolTable>(current.native()));
         SymbolTable* const symbols = into.symbolTables.back().get();
         symbols->setModuleName(module_name == main_file_name ? "__main__" : module_name);
         symbols->setHeaderName(SymbolTable::headerOf(module_name));
         into.drivers.push_back(std::make_unique<Driver>(debug_level, symbols, current.native()));
         Driver* const driver = into.drivers.back().get();

         const int result = driver->parse();
         if (result != 0) {
            return result;
         }
         if (driver->has_errors()) {
            return 1;
         }

         const FastModuleNode* fast = driver->get_program_ast();
         const bool isRootModule = module_name == main_file_name;
         into.modules.push_back(ParsedModule {current, module_name, symbols, fast, isRootModule});
         queueImports(*fast, source_dir, pending);
      }
      return std::nullopt;
   }

   int transpile(int argc, char** argv) {
      if (const std::optional<int> answered = answerQuery(argc, argv); answered.has_value()) {
         return answered.value();
      }
      if (argc < 2) {
         std::cerr << "usage: " << argv[0] << " [--output-dir DIR] <file.py>\n";
         return 1;
      }
      const std::string input_file_name(argv[argc - 1]);
      if (const std::string complaint = inputFileProblem(input_file_name); !complaint.empty()) {
         std::cerr << complaint << '\n';
         return 1;
      }
      const std::string main_file_name(getFilenameWithoutSuffix(input_file_name));
      const std::string output_dir_name(outputDirectory(argc, argv));
#ifdef NDEBUG
      const int debug_level = 0;
      yyset_debug(debug_level);
#else
      const int debug_level = 1;
#ifdef ENABLE_BISON_DEBUG_LOGGING
      yyset_debug(debug_level);
#else
      yyset_debug(0);
#endif
#endif

      CodeGeneratingVisitor cg_visitor(nullptr, output_dir_name, main_file_name, formatsTheOutput(argc, argv));
      //declared before the files below, because the ir in them points into the symbol
      //tables this holds rather than copying them, so it has to outlive them
      ParsedProject project;
      std::vector<std::unique_ptr<ir::OutputFile>> cpp_ast;

      //every module is parsed before any is checked, so that a name one module imports
      //from another already has a type by the time anything asks
      if (const std::optional<int> stopped = parseEveryModule(input_file_name, main_file_name, debug_level, project);
          stopped.has_value()) {
         return stopped.value();
      }

      std::map<std::string, const ParsedModule*> byName;
      std::ranges::transform(project.modules, std::inserter(byName, byName.end()),
                             [](const ParsedModule& module) { return std::pair {module.name, &module}; });
      //a module is checked only once everything it imports has been, so the order is
      //what imports what rather than what was found first
      for (const ParsedModule& module : dependencyOrder(project.modules, byName)) {
         resolveImportedSymbols(module, byName);
         if (!modulePassesTheChecks(*module.fast, module.symbols, module.path.native())) {
            return 1;
         }
         LoweringPass lowering(module.name, module.isRoot, module.symbols);
         std::vector<std::unique_ptr<ir::OutputFile>> lowered = lowering.lower(module.fast);
         if (lowering.has_errors()) {  // this should not happen because of the code being
                            // transpiled since all errors should have been caught
                            // in previous passes. if it happens it's an internal
                            // error, ie a fastidious bug
            return 1;
         }
         std::ranges::move(lowered, std::back_inserter(cpp_ast));
         //the symbol table of the module being generated is the one codegen needs
         if (module.isRoot) {
            cg_visitor.setSymbolTable(module.symbols);
         }
      }

      //the CMakeLists is written by the root module alone, so what the project needs -
      //Boost for a dict, among others - is a question about every file
      std::set<std::string> projectIncludes;
      for (const auto& file : cpp_ast) {
         if (file->getContent() != nullptr) {
            projectIncludes.merge(file->getContent()->getSourceIncludes());
         }
      }
      cg_visitor.setProjectIncludes(std::move(projectIncludes));
      for (const auto& file : cpp_ast) {
         if (cg_visitor.has_errors()) {
            break;
         }
         file->accept(&cg_visitor);
      }
      return cg_visitor.has_errors() ? 1 : 0;
   }

}  // namespace

/**
 * Nothing fastidious cannot do yet should reach the user as a SIGABRT. The passes
 * throw std::logic_error where a construct is unimplemented, which is a real
 * limitation rather than a crash, so it is reported as one and the exit code says
 * the file was refused.
 */
int main(int argc, char** argv) {
   try {
      return transpile(argc, argv);
   } catch (const std::logic_error& unimplemented) {
      std::cerr << "[ERROR] " << diagnostic::red() << "fastidious cannot transpile this yet: " << unimplemented.what()
                << diagnostic::plain() << '\n';
      return 1;
   } catch (const std::exception& failure) {
      std::cerr << "[ERROR] " << diagnostic::red() << "internal error in fastidious: " << failure.what()
                << diagnostic::plain() << '\n';
      return 1;
   }
}
