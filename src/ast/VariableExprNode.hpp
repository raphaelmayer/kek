#pragma once

#include "ExprNode.hpp"

#include <string>

namespace llvm {
  class Value;
}

namespace ast {
    
// VariableExprNode - Expression class for referencing a variable, like "a".
class VariableExprNode : public ExprNode {
  std::string name;

public:
  VariableExprNode(const std::string &name) : name(name) {}

  llvm::Value *codegen() override;
  const std::string &getName() const { return name; }
};

}