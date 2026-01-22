#pragma once

#include "ExprNode.hpp"

#include <memory>

namespace llvm {
  class Value;
}

namespace ast {

// IfExprNode - Expression class for if/then/else.
class IfExprNode : public ExprNode {
  std::unique_ptr<ExprNode> Cond, Then, Else;

public:
  IfExprNode(std::unique_ptr<ExprNode> Cond, std::unique_ptr<ExprNode> Then,
            std::unique_ptr<ExprNode> Else)
      : Cond(std::move(Cond)), Then(std::move(Then)), Else(std::move(Else)) {}

  llvm::Value *codegen() override;
};

}