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
  std::vector<std::pair<std::string, std::unique_ptr<ExprNode>>> VarNames;
  std::unique_ptr<ExprNode> Body;

public:
  VarExprNode(
      std::vector<std::pair<std::string, std::unique_ptr<ExprNode>>> VarNames,
      std::unique_ptr<ExprNode> Body)
      : VarNames(std::move(VarNames)), Body(std::move(Body)) {}

  llvm::Value *codegen() override;
};

}