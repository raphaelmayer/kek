#pragma once

#include "ExprNode.hpp"

#include <cassert>
#include <memory>
#include <string>
#include <vector>

namespace llvm {
  class Function;
}

namespace ast {

// PrototypeNode - This class represents the "prototype" for a function,
// which captures its name, and its argument names (thus implicitly the number
// of arguments the function takes), as well as if it is an operator.
class PrototypeNode {
  std::string name;
  std::vector<std::string> args;
  bool isOperator;
  unsigned precedence; // precedence if a binary op.

public:
  PrototypeNode(const std::string &name, std::vector<std::string> args,
               bool isOperator = false, unsigned precedence = 0)
      : name(name), args(std::move(args)), isOperator(isOperator),
        precedence(precedence) {}

  llvm::Function *codegen();
  const std::string &getName() const { return name; }

  bool isUnaryOp() const { return isOperator && args.size() == 1; }
  bool isBinaryOp() const { return isOperator && args.size() == 2; }

  char getOperatorName() const {
    assert(isUnaryOp() || isBinaryOp());
    return name[name.size() - 1];
  }

  unsigned getBinaryPrecedence() const { return precedence; }
};

}