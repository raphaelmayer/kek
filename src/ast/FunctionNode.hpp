#pragma once

#include "ExprNode.hpp"
#include "PrototypeNode.hpp"

#include <memory>

namespace llvm {
  class Function;
}

namespace ast {

// FunctionNode - This class represents a function definition itself.
class FunctionNode {
  std::unique_ptr<PrototypeNode> Proto;
  std::unique_ptr<ExprNode> Body;

public:
  FunctionNode(std::unique_ptr<PrototypeNode> Proto,
              std::unique_ptr<ExprNode> Body)
      : Proto(std::move(Proto)), Body(std::move(Body)) {}

  llvm::Function *codegen();
};

}