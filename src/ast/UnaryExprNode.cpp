#include "UnaryExprNode.hpp"
#include "../codegen.hpp"
#include "../log/log.hpp"

#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Value.h"

namespace ast {

llvm::Value *UnaryExprNode::codegen() {
  llvm::Value *operandVal = operandNode->codegen();
  if (!operandVal)
    return nullptr;

  llvm::Function *fn = getFunction(std::string("unary") + opcode);
  if (!fn)
    return log::logErrorV("Unknown unary operator");

  return llvmIrBuilder->CreateCall(fn, operandVal, "unop");
}

}