#include "CallExprNode.hpp"
#include "../codegen.hpp"
#include "../log/log.hpp"

#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Value.h"

namespace ast {

  llvm::Value *CallExprNode::codegen() {
    // Look up the name in the global module table.
    llvm::Function *calledFn = getFunction(fnName);
    if (!calledFn)
    return log::logErrorV("Unknown function referenced");
  
  // If argument mismatch error.
  if (calledFn->arg_size() != argNodes.size())
  return log::logErrorV("Incorrect # arguments passed");

std::vector<llvm::Value *> argVals;
for (unsigned i = 0, e = argNodes.size(); i != e; ++i) {
  argVals.push_back(argNodes[i]->codegen());
  if (!argVals.back())
    return nullptr;
}

return llvmIrBuilder->CreateCall(calledFn, argVals, "calltmp");
}

}