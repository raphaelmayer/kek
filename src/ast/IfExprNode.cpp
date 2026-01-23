#include "IfExprNode.hpp"
#include "../codegen.hpp"

#include "llvm/ADT/APFloat.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Value.h"

namespace ast {

  llvm::Value *IfExprNode::codegen() {
    llvm::Value *condVal = condNode->codegen();
    if (!condVal)
    return nullptr;
  
  // Convert condition to a bool by comparing non-equal to 0.0.
  condVal = llvmIrBuilder->CreateFCmpONE(
    condVal, llvm::ConstantFP::get(*llvmContext, llvm::APFloat(0.0)), "ifcond");
    
    llvm::Function *fn = llvmIrBuilder->GetInsertBlock()->getParent();
    
    // Create blocks for the then and else cases.  Insert the 'then' block at the
    // end of the function.
    llvm::BasicBlock *thenBB = llvm::BasicBlock::Create(*llvmContext, "then", fn);
    llvm::BasicBlock *elseBB = llvm::BasicBlock::Create(*llvmContext, "else");
    llvm::BasicBlock *mergeBB = llvm::BasicBlock::Create(*llvmContext, "ifcont");
    
    llvmIrBuilder->CreateCondBr(condVal, thenBB, elseBB);
    
    // Emit then value.
    llvmIrBuilder->SetInsertPoint(thenBB);
    
    llvm::Value *thenVal = thenNode->codegen();
    if (!thenVal)
    return nullptr;
  
  llvmIrBuilder->CreateBr(mergeBB);
  // Codegen of 'thenNode' can change the current block, update thenBB for the PHI.
  thenBB = llvmIrBuilder->GetInsertBlock();
  
  // Emit else block.
  fn->insert(fn->end(), elseBB);
  llvmIrBuilder->SetInsertPoint(elseBB);
  
  llvm::Value *elseVal = elseNode->codegen();
  if (!elseVal)
  return nullptr;

llvmIrBuilder->CreateBr(mergeBB);
// Codegen of 'elseNode' can change the current block, update elseBB for the PHI.
elseBB = llvmIrBuilder->GetInsertBlock();

// Emit merge block.
fn->insert(fn->end(), mergeBB);
llvmIrBuilder->SetInsertPoint(mergeBB);
llvm::PHINode *phiNode = llvmIrBuilder->CreatePHI(llvm::Type::getDoubleTy(*llvmContext), 2, "iftmp");

phiNode->addIncoming(thenVal, thenBB);
phiNode->addIncoming(elseVal, elseBB);
return phiNode;
}

}