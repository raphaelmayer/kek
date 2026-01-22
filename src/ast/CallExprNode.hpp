#pragma once

#include "ExprNode.hpp"

#include <memory>
#include <string>
#include <vector>

namespace llvm {
  class Value;
}

namespace ast {

// CallExprNode - Expression class for function calls.
class CallExprNode : public ExprNode {
  std::string Callee;
  std::vector<std::unique_ptr<ExprNode>> Args;

public:
  CallExprNode(const std::string &Callee,
              std::vector<std::unique_ptr<ExprNode>> Args)
      : Callee(Callee), Args(std::move(Args)) {}

  llvm::Value *codegen() override;
};

}