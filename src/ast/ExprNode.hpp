#pragma once

namespace llvm {
  class Value;
}

namespace ast {
    
// ExprNode - Base class for all expression nodes.
class ExprNode {
public:
  virtual ~ExprNode() = default;

  virtual llvm::Value *codegen() = 0;
};

}