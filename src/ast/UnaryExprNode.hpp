#pragma once

#include "ExprNode.hpp"

#include <memory>

namespace llvm {
  class Value;
}

namespace ast {

// UnaryExprNode - Expression class for a unary operator.
class UnaryExprNode : public ExprNode {
  char Opcode;
  std::unique_ptr<ExprNode> Operand;

public:
  UnaryExprNode(char Opcode, std::unique_ptr<ExprNode> Operand)
      : Opcode(Opcode), Operand(std::move(Operand)) {}

  llvm::Value *codegen() override;
};

}