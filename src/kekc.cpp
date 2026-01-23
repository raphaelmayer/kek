#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/LegacyPassManager.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Target/TargetMachine.h"
#include "llvm/Target/TargetOptions.h"
#include "llvm/TargetParser/Host.h"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <vector>
#include <fstream>
#include <iostream>

#include "lexer/token.hpp"
#include "codegen.hpp"
#include "parser/parser.hpp"

using namespace llvm;
using namespace llvm::sys;

static void handleDefinition() {
  if (auto fnNode = parser::parseDefinition()) {
    if (auto *fnIR = fnNode->codegen()) {
      fprintf(stderr, "Read function definition:");
      fnIR->print(errs());
      fprintf(stderr, "\n");
    }
  } else {
    // Skip token for error recovery.
    parser::getNextToken();
  }
}

static void handleExtern() {
  if (auto protoNode = parser::parseExtern()) {
    if (auto *fnIR = protoNode->codegen()) {
      fprintf(stderr, "Read extern: ");
      fnIR->print(errs());
      fprintf(stderr, "\n");
      fnPrototypes[protoNode->getName()] = std::move(protoNode);
    }
  } else {
    // Skip token for error recovery.
    parser::getNextToken();
  }
}

static void handleTopLevelExpression() {
  // Evaluate a top-level expression into an anonymous function.
  if (auto fnNode = parser::parseTopLevelExpr()) {
    fnNode->codegen();
  } else {
    // Skip token for error recovery.
    parser::getNextToken();
  }
}

// top ::= definition | external | expression | ';'
static void mainLoop() {
  while (true) {
    switch (parser::currentToken) {
    case lexer::tok_eof:
      return;
    case ';': // ignore top-level semicolons.
      parser::getNextToken();
      break;
    case lexer::tok_def:
      handleDefinition();
      break;
    case lexer::tok_extern:
      handleExtern();
      break;
    default:
      handleTopLevelExpression();
      break;
    }
  }
}

//===----------------------------------------------------------------------===//
// "Library" functions that can be "extern'd" from user code.
//===----------------------------------------------------------------------===//

// #ifdef _WIN32
// #define DLLEXPORT __declspec(dllexport)
// #else
// #define DLLEXPORT
// #endif

// // putchard - putchar that takes a double and returns 0.
// extern "C" DLLEXPORT double putchard(double X) {
//   fputc((char)X, stderr);
//   return 0;
// }

// // printd - printf that takes a double prints it as "%f\n", returning 0.
// extern "C" DLLEXPORT double printd(double X) {
//   fprintf(stderr, "%f\n", X);
//   return 0;
// }

//===----------------------------------------------------------------------===//
// Main driver code.
//===----------------------------------------------------------------------===//

namespace compiler {
  int compile() {
    // Initialize the target registry etc.
    InitializeAllTargetInfos();
    InitializeAllTargets();
    InitializeAllTargetMCs();
    InitializeAllAsmParsers();
    InitializeAllAsmPrinters();

    auto TargetTriple = sys::getDefaultTargetTriple();
    llvmModule->setTargetTriple(TargetTriple);

    std::string Error;
    auto Target = TargetRegistry::lookupTarget(TargetTriple, Error);

    // Print an error and exit if we couldn't find the requested target.
    // This generally occurs if we've forgotten to initialise the
    // TargetRegistry or we have a bogus target triple.
    if (!Target) {
      errs() << Error;
      return 1;
    }

    auto CPU = "generic";
    auto Features = "";

    TargetOptions opt;
    auto TheTargetMachine = Target->createTargetMachine(
        TargetTriple, CPU, Features, opt, Reloc::PIC_);

    llvmModule->setDataLayout(TheTargetMachine->createDataLayout());

    auto Filename = "output.o";
    std::error_code EC;
    raw_fd_ostream dest(Filename, EC, sys::fs::OF_None);

    if (EC) {
      errs() << "Could not open file: " << EC.message();
      return 1;
    }

    legacy::PassManager pass;
    auto FileType = CodeGenFileType::ObjectFile;

    if (TheTargetMachine->addPassesToEmitFile(pass, dest, nullptr, FileType)) {
      errs() << "TheTargetMachine can't emit a file of this type";
      return 1;
    }

    pass.run(*llvmModule);
    dest.flush();

    outs() << "Wrote " << Filename << "\n";

    return 0;
  }
}

//kekc
int main(int argc, char* argv[])
{
  // Printing the count of command-line arguments.
  std::cout << "Number of arguments: " << argc << "\n";

  // Iterating through each argument and print its index and value.
  for (int i = 0; i < argc; i++) {
    std::cout << "Argument " << i << ": " << argv[i] << "\n";
  }

  if (argc < 2) {
    std::cout << "No source file\n";
    return 1;
  }

  const std::string& path = argv[1];
  std::ifstream file(path);
  parser::in = &file;  // TODO: really dont like this, but also passing the stream around everywhere is tedious. 
                      // I need to come up with a good ownership/responsibility model.

  // if (!file.is_open()) {
  if (!parser::in->is_open()) {
    std::cout << "Failed to open file " << path << "\n";
    return 1;
  }
  // Install standard binary operators.
  // 1 is lowest precedence.
  parser::binOpPrecedence['<'] = 10;
  parser::binOpPrecedence['+'] = 20;
  parser::binOpPrecedence['-'] = 20;
  parser::binOpPrecedence['*'] = 40; // highest.

  initializeModuleAndPassManager();
  
  parser::getNextToken();
  mainLoop();

  compiler::compile();

  return 0;
}

// int main() {
//   // Install standard binary operators.
//   // 1 is lowest precedence.
//   parser::binOpPrecedence['<'] = 10;
//   parser::binOpPrecedence['+'] = 20;
//   parser::binOpPrecedence['-'] = 20;
//   parser::binOpPrecedence['*'] = 40; // highest.

//   // Prime the first token.
//   fprintf(stderr, "ready> ");
//   parser::getNextToken();

//   initializeModuleAndPassManager();

//   // Run the main "interpreter loop" now.
//   mainLoop();

//   // Initialize the target registry etc.
//   InitializeAllTargetInfos();
//   InitializeAllTargets();
//   InitializeAllTargetMCs();
//   InitializeAllAsmParsers();
//   InitializeAllAsmPrinters();

//   auto TargetTriple = sys::getDefaultTargetTriple();
//   llvmModule->setTargetTriple(TargetTriple);

//   std::string Error;
//   auto Target = TargetRegistry::lookupTarget(TargetTriple, Error);

//   // Print an error and exit if we couldn't find the requested target.
//   // This generally occurs if we've forgotten to initialise the
//   // TargetRegistry or we have a bogus target triple.
//   if (!Target) {
//     errs() << Error;
//     return 1;
//   }

//   auto CPU = "generic";
//   auto Features = "";

//   TargetOptions opt;
//   auto TheTargetMachine = Target->createTargetMachine(
//       TargetTriple, CPU, Features, opt, Reloc::PIC_);

//   llvmModule->setDataLayout(TheTargetMachine->createDataLayout());

//   auto Filename = "output.o";
//   std::error_code EC;
//   raw_fd_ostream dest(Filename, EC, sys::fs::OF_None);

//   if (EC) {
//     errs() << "Could not open file: " << EC.message();
//     return 1;
//   }

//   legacy::PassManager pass;
//   auto FileType = CodeGenFileType::ObjectFile;

//   if (TheTargetMachine->addPassesToEmitFile(pass, dest, nullptr, FileType)) {
//     errs() << "TheTargetMachine can't emit a file of this type";
//     return 1;
//   }

//   pass.run(*llvmModule);
//   dest.flush();

//   outs() << "Wrote " << Filename << "\n";

//   return 0;
// }