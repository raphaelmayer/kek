#pragma once

#include "ExprNode.hpp"

#include <memory>

namespace llvm {
  class Value;
}

namespace ast {

// BinaryExprNode - Expression class for a binary operator.
class BinaryExprNode : public ExprNode {
  char op;
  std::unique_ptr<ExprNode> lhs, rhs;

public:
  BinaryExprNode(char op, std::unique_ptr<ExprNode> lhs,
                std::unique_ptr<ExprNode> rhs)
      : op(op), lhs(std::move(lhs)), rhs(std::move(rhs)) {}

  llvm::Value *codegen() override;
};

}