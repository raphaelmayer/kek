#pragma once

#include "llvm/ADT/StringRef.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Type.h"
#include "llvm/Support/Error.h"

#include <map>
#include <memory>
#include <iostream>

#include "ast/PrototypeNode.hpp"
#include "ast/ExprNode.hpp"

static std::unique_ptr<llvm::LLVMContext> TheContext;
static std::unique_ptr<llvm::Module> TheModule;
static std::unique_ptr<llvm::IRBuilder<>> Builder;
static std::map<std::string, llvm::AllocaInst *> NamedValues;
static std::map<std::string, std::unique_ptr<ast::PrototypeNode>> FunctionProtos;
static llvm::ExitOnError ExitOnErr;

// namespace logger {
/// LogError* - These are little helper functions for error handling.
inline std::unique_ptr<ast::ExprNode> LogError(const char *Str) {
  fprintf(stderr, "Error: %s\n", Str);
  return nullptr;
}

inline std::unique_ptr<ast::PrototypeNode> LogErrorP(const char *Str) {
  LogError(Str);
  return nullptr;
}

inline llvm::Value *LogErrorV(const char *Str) {
  LogError(Str);
  return nullptr;
}

// }

inline llvm::Function *getFunction(std::string Name) {
  std::cout << "getFunction("<<Name<<")\n";
  if (!TheModule)
    std::cout << "TheModule is nulL!\n";
  // First, see if the function has already been added to the current module.
  if (auto *F = TheModule->getFunction(Name)) {
    std::cout << "F ok\n";
    return F;
  }
  std::cout << "getFunction()\n";
  // If not, check whether we can codegen the declaration from some existing
  // prototype.
  auto FI = FunctionProtos.find(Name);
  if (FI != FunctionProtos.end())
    return FI->second->codegen();

  std::cout << "getFunction()\n";
  // If no existing prototype exists, return null.
  return nullptr;
}

/// CreateEntryBlockAlloca - Create an alloca instruction in the entry block of
/// the function.  This is used for mutable variables etc.
static llvm::AllocaInst *CreateEntryBlockAlloca(llvm::Function *TheFunction,
                                          llvm::StringRef VarName) {
  llvm::IRBuilder<> TmpB(&TheFunction->getEntryBlock(),
                   TheFunction->getEntryBlock().begin());
  return TmpB.CreateAlloca(llvm::Type::getDoubleTy(*TheContext), nullptr, VarName);
}

inline static void InitializeModuleAndPassManager() {
  // Open a new module.
  TheContext = std::make_unique<llvm::LLVMContext>();
  TheModule = std::make_unique<llvm::Module>("my cool jit", *TheContext);

  // Create a new builder for the module.
  Builder = std::make_unique<llvm::IRBuilder<>>(*TheContext);
}