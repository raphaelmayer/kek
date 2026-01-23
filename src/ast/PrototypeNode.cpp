#include "PrototypeNode.hpp"
#include "../codegen.hpp"

#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Type.h"

#include <vector>

namespace ast {
    
llvm::Function *PrototypeNode::codegen() {
  // Make the function type:  double(double,double) etc.
  std::vector<llvm::Type *> Doubles(args.size(), llvm::Type::getDoubleTy(*llvmContext));
  llvm::FunctionType *fnType =
      llvm::FunctionType::get(llvm::Type::getDoubleTy(*llvmContext), Doubles, false);

  llvm::Function *fn =
      llvm::Function::Create(fnType, llvm::Function::ExternalLinkage, name, llvmModule.get());

  // Set names for all arguments.
  unsigned i = 0;
  for (auto &arg : fn->args())
    arg.setName(args[i++]);

  return fn;
}

}