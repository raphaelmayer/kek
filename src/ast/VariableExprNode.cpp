#include "VariableExprNode.hpp"
#include "../codegen.hpp"

#include "llvm/IR/Constants.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Value.h"

namespace ast {

llvm::Value *VariableExprNode::codegen() {
  // Look this variable up in the function.
  llvm::Value *V = NamedValues[Name];
  if (!V)
    return LogErrorV("Unknown variable name");

  // Load the value.
  return Builder->CreateLoad(llvm::Type::getDoubleTy(*TheContext), V, Name.c_str());
}

}