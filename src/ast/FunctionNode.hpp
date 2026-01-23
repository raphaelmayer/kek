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
  std::unique_ptr<PrototypeNode> protoNode;
  std::unique_ptr<ExprNode> bodyNode;

public:
  FunctionNode(std::unique_ptr<PrototypeNode> protoNode,
              std::unique_ptr<ExprNode> bodyNode)
      : protoNode(std::move(protoNode)), bodyNode(std::move(bodyNode)) {}

  llvm::Function *codegen();
};

}