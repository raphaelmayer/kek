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
#include "log/log.hpp"

// inline to "act like a singleton"
inline std::unique_ptr<llvm::LLVMContext> llvmContext;
inline std::unique_ptr<llvm::Module> llvmModule;
inline std::unique_ptr<llvm::IRBuilder<>> llvmIrBuilder;
inline std::map<std::string, llvm::AllocaInst *> vars;
inline std::map<std::string, std::unique_ptr<ast::PrototypeNode>> fnPrototypes;
inline llvm::ExitOnError exitOnErr;

inline llvm::Function *getFunction(std::string Name) {
  // LOG("getFunction(" << Name << ")");

  // First, see if the function has already been added to the current module.
  if (auto *fn = llvmModule->getFunction(Name)) {
    return fn;
  }

  // If not, check whether we can codegen the declaration from some existing prototype.
  auto fsig = fnPrototypes.find(Name);
  if (fsig != fnPrototypes.end())
    return fsig->second->codegen();

  // If no existing prototype exists, return null.
  return nullptr;
}

// createEntryBlockAlloca - Create an alloca instruction in the entry block of
// the function.  This is used for mutable variables etc.
static llvm::AllocaInst *createEntryBlockAlloca(llvm::Function *fn,
                                          llvm::StringRef varName) {
  llvm::IRBuilder<> tmp(&fn->getEntryBlock(), fn->getEntryBlock().begin());
  return tmp.CreateAlloca(llvm::Type::getDoubleTy(*llvmContext), nullptr, varName);
}

inline static void initializeModuleAndPassManager() {
  // Open a new module.
  llvmContext = std::make_unique<llvm::LLVMContext>();
  llvmModule = std::make_unique<llvm::Module>("my cool jit", *llvmContext);

  // Create a new llvmIrBuilder for the module.
  llvmIrBuilder = std::make_unique<llvm::IRBuilder<>>(*llvmContext);
}