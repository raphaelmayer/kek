#include "CallExprNode.hpp"
#include "../codegen.hpp"

#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Value.h"

namespace ast {

  llvm::Value *CallExprNode::codegen() {
    // Look up the name in the global module table.
    llvm::Function *CalleeF = getFunction(Callee);
    if (!CalleeF)
    return LogErrorV("Unknown function referenced");
  
  // If argument mismatch error.
  if (CalleeF->arg_size() != Args.size())
  return LogErrorV("Incorrect # arguments passed");

std::vector<llvm::Value *> ArgsV;
for (unsigned i = 0, e = Args.size(); i != e; ++i) {
  ArgsV.push_back(Args[i]->codegen());
  if (!ArgsV.back())
  return nullptr;
}

return Builder->CreateCall(CalleeF, ArgsV, "calltmp");
}

}