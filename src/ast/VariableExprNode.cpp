#include "VariableExprNode.hpp"
#include "../codegen.hpp"
#include "../log/log.hpp"

#include "llvm/IR/Constants.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Value.h"

namespace ast {

llvm::Value *VariableExprNode::codegen() {
  // Look this variable up in the function.
  llvm::Value *val = vars[name];
  if (!val)
    return log::logErrorV("Unknown variable name");

  // Load the value.
  return llvmIrBuilder->CreateLoad(llvm::Type::getDoubleTy(*llvmContext), val, name.c_str());
}

}