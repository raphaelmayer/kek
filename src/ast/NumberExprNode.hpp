#pragma once

#include "ExprNode.hpp"

namespace llvm {
  class Value;
}

namespace ast {
    
// NumberExprNode - Expression class for numeric literals like "1.0".
class NumberExprNode : public ExprNode {
  double Val;

public:
  NumberExprNode(double Val) : Val(Val) {}

  llvm::Value *codegen() override;
};

}