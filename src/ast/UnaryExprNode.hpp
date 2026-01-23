#pragma once

#include "ExprNode.hpp"

#include <memory>

namespace llvm {
  class Value;
}

namespace ast {

// UnaryExprNode - Expression class for a unary operator.
class UnaryExprNode : public ExprNode {
  char opcode;
  std::unique_ptr<ExprNode> operandNode;

public:
  UnaryExprNode(char opcode, std::unique_ptr<ExprNode> operandNode)
      : opcode(opcode), operandNode(std::move(operandNode)) {}

  llvm::Value *codegen() override;
};

}