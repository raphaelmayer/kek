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
  std::string fnName;
  std::vector<std::unique_ptr<ExprNode>> argNodes;

public:
  CallExprNode(const std::string &fnName,
              std::vector<std::unique_ptr<ExprNode>> argNodes)
      : fnName(fnName), argNodes(std::move(argNodes)) {}

  llvm::Value *codegen() override;
};

}