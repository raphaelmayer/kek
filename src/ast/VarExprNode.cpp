#include "VarExprNode.hpp"
#include "../codegen.hpp"

#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Value.h"

#include "ExprNode.hpp"

namespace ast {
    
llvm::Value *VarExprNode::codegen() {
  std::vector<llvm::AllocaInst *> oldBindings;

  llvm::Function *fn = llvmIrBuilder->GetInsertBlock()->getParent();

  // Register all variables and emit their initializer.
  for (unsigned i = 0, e = varNodes.size(); i != e; ++i) {
    const std::string &varName = varNodes[i].first;
    ExprNode *initNode = varNodes[i].second.get();

    // Emit the initializer before adding the variable to scope, this prevents
    // the initializer from referencing the variable itself, and permits stuff
    // like this:
    //  var a = 1 in
    //    var a = a in ...   # refers to outer 'a'.
    llvm::Value *initVal;
    if (initNode) {
      initVal = initNode->codegen();
      if (!initVal)
        return nullptr;
    } else { // If not specified, use 0.0.
      initVal = llvm::ConstantFP::get(*llvmContext, llvm::APFloat(0.0));
    }

    llvm::AllocaInst *alloca = createEntryBlockAlloca(fn, varName);
    llvmIrBuilder->CreateStore(initVal, alloca);

    // Remember the old variable binding so that we can restore the binding when
    // we unrecurse.
    oldBindings.push_back(vars[varName]);

    // Remember this binding.
    vars[varName] = alloca;
  }

  // Codegen the body, now that all vars are in scope.
  llvm::Value *bodyVal = bodyNode->codegen();
  if (!bodyVal)
    return nullptr;

  // Pop all our variables from scope.
  for (unsigned i = 0, e = varNodes.size(); i != e; ++i)
    vars[varNodes[i].first] = oldBindings[i];

  // Return the body computation.
  return bodyVal;
}

}