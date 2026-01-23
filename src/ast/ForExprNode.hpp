#pragma once

#include "ExprNode.hpp"

#include <memory>
#include <string>

namespace llvm {
  class Value;
}

namespace ast {

// ForExprNode - Expression class for for/in.
class ForExprNode : public ExprNode {
  std::string varName;
  std::unique_ptr<ExprNode> startNode, endNode, stepNode, bodyNode;

public:
  ForExprNode(const std::string &varName, std::unique_ptr<ExprNode> startNode,
             std::unique_ptr<ExprNode> endNode, std::unique_ptr<ExprNode> stepNode,
             std::unique_ptr<ExprNode> bodyNode)
      : varName(varName), startNode(std::move(startNode)), endNode(std::move(endNode)),
        stepNode(std::move(stepNode)), bodyNode(std::move(bodyNode)) {}

  llvm::Value *codegen() override;
};

}