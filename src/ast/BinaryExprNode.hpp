#pragma once

#include "ExprNode.hpp"

#include <memory>

namespace llvm {
  class Value;
}

namespace ast {

// BinaryExprNode - Expression class for a binary operator.
class BinaryExprNode : public ExprNode {
  char Op;
  std::unique_ptr<ExprNode> LHS, RHS;

public:
  BinaryExprNode(char Op, std::unique_ptr<ExprNode> LHS,
                std::unique_ptr<ExprNode> RHS)
      : Op(Op), LHS(std::move(LHS)), RHS(std::move(RHS)) {}

  llvm::Value *codegen() override;
};

}