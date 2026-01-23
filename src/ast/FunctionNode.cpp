#include "FunctionNode.hpp"
#include "../codegen.hpp"

#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Value.h"
#include "llvm/IR/Verifier.h"

#include "../parser/parser.hpp"

#include <iostream>
namespace ast {
    
llvm::Function *FunctionNode::codegen() {
  // Transfer ownership of the prototype to the fnPrototypes map, but keep a
  // reference to it for use below.
  auto &protoRef = *protoNode;
  fnPrototypes[protoNode->getName()] = std::move(protoNode);
  llvm::Function *fn = getFunction(protoRef.getName());
  if (!fn) {
    return nullptr;
  }

  // If this is an operator, install it.
  if (protoRef.isBinaryOp())
    parser::binOpPrecedence[protoRef.getOperatorName()] = protoRef.getBinaryPrecedence();

  // Create a new basic block to start insertion into.
  llvm::BasicBlock *bb = llvm::BasicBlock::Create(*llvmContext, "entry", fn);
  llvmIrBuilder->SetInsertPoint(bb);

  // Record the function arguments in the vars map.
  vars.clear();
  for (auto &arg : fn->args()) {
    // Create an alloca for this variable.
    llvm::AllocaInst *alloca = createEntryBlockAlloca(fn, arg.getName());

    // Store the initial value into the alloca.
    llvmIrBuilder->CreateStore(&arg, alloca);

    // Add arguments to variable symbol table.
    vars[std::string(arg.getName())] = alloca;
  }

  if (llvm::Value *retVal = bodyNode->codegen()) {
    // Finish off the function.
    llvmIrBuilder->CreateRet(retVal);

    // Validate the generated code, checking for consistency.
    verifyFunction(*fn);

    return fn;
  }

  // Error reading body, remove function.
  fn->eraseFromParent();

  if (protoRef.isBinaryOp())
    parser::binOpPrecedence.erase(protoRef.getOperatorName());
  return nullptr;
}

}