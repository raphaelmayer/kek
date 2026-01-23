#include "BinaryExprNode.hpp"
#include "VariableExprNode.hpp"
#include "../codegen.hpp"
#include "../log/log.hpp"

#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Value.h"

namespace ast {

llvm::Value *BinaryExprNode::codegen() {
  // Special case '=' because we don't want to emit the lhs as an expression.
  if (op == '=') {
    // Assignment requires the lhs to be an identifier.
    // This assume we're building without RTTI because LLVM builds that way by
    // default.  If you build LLVM with RTTI this can be changed to a
    // dynamic_cNode for automatic error checking.
    VariableExprNode *lhsNode = static_cast<VariableExprNode *>(lhs.get());
    if (!lhsNode)
      return log::logErrorV("destination of '=' must be a variable");
    // Codegen the rhs.
    llvm::Value *val = rhs->codegen();
    if (!val)
      return nullptr;

    // Look up the name.
    llvm::Value *var = vars[lhsNode->getName()];
    if (!var)
      return log::logErrorV("Unknown variable name");

    llvmIrBuilder->CreateStore(val, var);
    return val;
  }

  llvm::Value *l = lhs->codegen();
  llvm::Value *r = rhs->codegen();
  if (!l || !r)
    return nullptr;

  switch (op) {
  case '+':
    return llvmIrBuilder->CreateFAdd(l, r, "addtmp");
  case '-':
    return llvmIrBuilder->CreateFSub(l, r, "subtmp");
  case '*':
    return llvmIrBuilder->CreateFMul(l, r, "multmp");
  case '<':
    l = llvmIrBuilder->CreateFCmpULT(l, r, "cmptmp");
    // Convert bool 0/1 to double 0.0 or 1.0
    return llvmIrBuilder->CreateUIToFP(l, llvm::Type::getDoubleTy(*llvmContext), "booltmp");
  default:
    break;
  }

  // If it wasn't a builtin binary operator, it must be a user defined one. Emit
  // a call to it.
  llvm::Function *fn = getFunction(std::string("binary") + op);
  assert(fn && "binary operator not found!");

  llvm::Value *ops[] = {l, r};
  return llvmIrBuilder->CreateCall(fn, ops, "binop");
}

}