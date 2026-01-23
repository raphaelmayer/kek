#include "NumberExprNode.hpp"
#include "../codegen.hpp"

#include "llvm/ADT/APFloat.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Value.h"

namespace ast {

llvm::Value *NumberExprNode::codegen() {
    return llvm::ConstantFP::get(*llvmContext, llvm::APFloat(val));
}

}