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
  std::string VarName;
  std::unique_ptr<ExprNode> Start, End, Step, Body;

public:
  ForExprNode(const std::string &VarName, std::unique_ptr<ExprNode> Start,
             std::unique_ptr<ExprNode> End, std::unique_ptr<ExprNode> Step,
             std::unique_ptr<ExprNode> Body)
      : VarName(VarName), Start(std::move(Start)), End(std::move(End)),
        Step(std::move(Step)), Body(std::move(Body)) {}

  llvm::Value *codegen() override;
};

}