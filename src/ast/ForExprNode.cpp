#include "ForExprNode.hpp"
#include "../codegen.hpp"

#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Value.h"

namespace ast {
    
// Output for-loop as:
//   var = alloca double
//   ...
//   start = startexpr
//   store start -> var
//   goto loop
// loop:
//   ...
//   bodyexpr
//   ...
// loopend:
//   step = stepexpr
//   endcond = endexpr
//
//   curvar = load var
//   nextvar = curvar + step
//   store nextvar -> var
//   br endcond, loop, endloop
// outloop:
llvm::Value *ForExprNode::codegen() {
  llvm::Function *fn = llvmIrBuilder->GetInsertBlock()->getParent();

  // Create an alloca for the variable in the entry block.
  llvm::AllocaInst *alloca = createEntryBlockAlloca(fn, varName);

  // Emit the start code first, without 'variable' in scope.
  llvm::Value *startVal = startNode->codegen();
  if (!startVal)
    return nullptr;

  // Store the value into the alloca.
  llvmIrBuilder->CreateStore(startVal, alloca);

  // Make the new basic block for the loop header, inserting after current
  // block.
  llvm::BasicBlock *loopBB = llvm::BasicBlock::Create(*llvmContext, "loop", fn);

  // Insert an explicit fall through from the current block to the loopBB.
  llvmIrBuilder->CreateBr(loopBB);

  // Start insertion in loopBB.
  llvmIrBuilder->SetInsertPoint(loopBB);

  // Within the loop, the variable is defined equal to the PHI node.  If it
  // shadows an existing variable, we have to restore it, so save it now.
  llvm::AllocaInst *oldVal = vars[varName];
  vars[varName] = alloca;

  // Emit the body of the loop.  This, like any other expr, can change the
  // current BB.  Note that we ignore the value computed by the body, but don't
  // allow an error.
  if (!bodyNode->codegen())
    return nullptr;

  // Emit the step value.
  llvm::Value *stepVal = nullptr;
  if (stepNode) {
    stepVal = stepNode->codegen();
    if (!stepVal)
      return nullptr;
  } else {
    // If not specified, use 1.0.
    stepVal = llvm::ConstantFP::get(*llvmContext, llvm::APFloat(1.0));
  }

  // Compute the end condition.
  llvm::Value *endCond = endNode->codegen();
  if (!endCond)
    return nullptr;

  // Reload, increment, and restore the alloca.  This handles the case where
  // the body of the loop mutates the variable.
  llvm::Value *currVar = llvmIrBuilder->CreateLoad(llvm::Type::getDoubleTy(*llvmContext), alloca,
                                      varName.c_str());
  llvm::Value *nextVar = llvmIrBuilder->CreateFAdd(currVar, stepVal, "nextvar");
  llvmIrBuilder->CreateStore(nextVar, alloca);

  // Convert condition to a bool by comparing non-equal to 0.0.
  endCond = llvmIrBuilder->CreateFCmpONE(
      endCond, llvm::ConstantFP::get(*llvmContext, llvm::APFloat(0.0)), "loopcond");

  // Create the "after loop" block and insert it.
  llvm::BasicBlock *afterBB =
      llvm::BasicBlock::Create(*llvmContext, "afterloop", fn);

  // Insert the conditional branch into the end of LoopEndBB.
  llvmIrBuilder->CreateCondBr(endCond, loopBB, afterBB);

  // Any new code will be inserted in afterBB.
  llvmIrBuilder->SetInsertPoint(afterBB);

  // Restore the unshadowed variable.
  if (oldVal)
    vars[varName] = oldVal;
  else
    vars.erase(varName);

  // for expr always returns 0.0.
  return llvm::Constant::getNullValue(llvm::Type::getDoubleTy(*llvmContext));
}

}