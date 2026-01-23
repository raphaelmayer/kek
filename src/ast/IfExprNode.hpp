#pragma once

#include "ExprNode.hpp"

#include <memory>

namespace llvm {
  class Value;
}

namespace ast {

// IfExprNode - Expression class for if/then/else.
class IfExprNode : public ExprNode {
  std::unique_ptr<ExprNode> condNode, thenNode, elseNode;

public:
  IfExprNode(std::unique_ptr<ExprNode> condNode, std::unique_ptr<ExprNode> thenNode,
            std::unique_ptr<ExprNode> elseNode)
      : condNode(std::move(condNode)), thenNode(std::move(thenNode)), elseNode(std::move(elseNode)) {}

  llvm::Value *codegen() override;
};

}