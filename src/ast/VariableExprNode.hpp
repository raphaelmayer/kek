#pragma once

#include "ExprNode.hpp"

#include <string>

namespace llvm {
  class Value;
}

namespace ast {
    
// VariableExprNode - Expression class for referencing a variable, like "a".
class VariableExprNode : public ExprNode {
  std::string Name;

public:
  VariableExprNode(const std::string &Name) : Name(Name) {}

  llvm::Value *codegen() override;
  const std::string &getName() const { return Name; }
};

}