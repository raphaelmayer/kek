#pragma once

#include "ExprNode.hpp"

#include <memory>
#include <utility>
#include <vector>

namespace llvm {
  class Value;
}

namespace ast {

// VarExprNode - Expression class for var/in
class VarExprNode : public ExprNode {
  std::vector<std::pair<std::string, std::unique_ptr<ExprNode>>> varNodes;
  std::unique_ptr<ExprNode> bodyNode;

public:
  VarExprNode(
      std::vector<std::pair<std::string, std::unique_ptr<ExprNode>>> varNodes,
      std::unique_ptr<ExprNode> bodyNode)
      : varNodes(std::move(varNodes)), bodyNode(std::move(bodyNode)) {}

  llvm::Value *codegen() override;
};

}