#pragma once

#include "../lexer/lexer.hpp"
#include "../ast/BinaryExprNode.hpp"
#include "../ast/CallExprNode.hpp"
#include "../ast/ExprNode.hpp"
#include "../ast/ForExprNode.hpp"
#include "../ast/FunctionNode.hpp"
#include "../ast/IfExprNode.hpp"
#include "../ast/NumberExprNode.hpp"
#include "../ast/PrototypeNode.hpp"
#include "../ast/UnaryExprNode.hpp"
#include "../ast/VarExprNode.hpp"
#include "../ast/VariableExprNode.hpp"
#include "../log/log.hpp"
#include <map>

using namespace ast;

namespace parser {

    // currentToken/getNextToken - Provide a simple token buffer.  currentToken is the current
    // token the parser is looking at.  getNextToken reads another token from the
    // lexer and updates currentToken with its results.
    inline int currentToken;
    // static int getNextToken() { return currentToken = lexer::getToken(); }
    
    // binOpPrecedence - This holds the precedence for each binary operator that is
    // defined.
    inline std::map<char, int> binOpPrecedence;

    inline std::ifstream *in;
    static int getNextToken() { 
        currentToken = lexer::getToken(in);
        // LOG("Token: " << currentToken << "\n");
        return currentToken;
    }

    // getTokenPrecedence - Get the precedence of the pending binary operator token.
    static int getTokenPrecedence() {
        if (!isascii(currentToken))
            return -1;

        // Make sure it's a declared binop.
        int precedence = binOpPrecedence[currentToken];
        if (precedence <= 0)
            return -1;
        return precedence;
    }


static std::unique_ptr<ExprNode> parseExpr();

// numberexpr ::= number
static std::unique_ptr<ExprNode> parseNumberExpr() {
  auto node = std::make_unique<NumberExprNode>(lexer::numValue);
  getNextToken(); // consume the number
  return std::move(node);
}

// parenexpr ::= '(' expression ')'
static std::unique_ptr<ExprNode> parseParenExpr() {
  getNextToken(); // eat (.
  auto node = parseExpr();
  if (!node)
    return nullptr;

  if (currentToken != ')')
    return log::logError("expected ')'");
  getNextToken(); // eat ).
  return node;
}

// identifierexpr
//   ::= identifier
//   ::= identifier '(' expression* ')'
static std::unique_ptr<ExprNode> parseIdentifierExpr() {
  std::string idName = lexer::identifier;

  getNextToken(); // eat identifier.

  if (currentToken != '(') // Simple variable ref.
    return std::make_unique<VariableExprNode>(idName);

  // Call.
  getNextToken(); // eat (
  std::vector<std::unique_ptr<ExprNode>> args;
  if (currentToken != ')') {
    while (true) {
      if (auto arg = parseExpr())
        args.push_back(std::move(arg));
      else
        return nullptr;

      if (currentToken == ')')
        break;

      if (currentToken != ',')
        return log::logError("Expected ')' or ',' in argument list");
      getNextToken();
    }
  }

  // Eat the ')'.
  getNextToken();

  return std::make_unique<CallExprNode>(idName, std::move(args));
}

// ifexpr ::= 'if' expression 'then' expression 'else' expression
static std::unique_ptr<ExprNode> parseIfExpr() {
  getNextToken(); // eat the if.

  // condition.
  auto cond = parseExpr();
  if (!cond)
    return nullptr;

  if (currentToken != lexer::tok_then)
    return log::logError("expected then");
  getNextToken(); // eat the then

  auto trueCase = parseExpr();
  if (!trueCase)
    return nullptr;

  if (currentToken != lexer::tok_else)
    return log::logError("expected else");

  getNextToken();

  auto falseCase = parseExpr();
  if (!falseCase)
    return nullptr;

  return std::make_unique<IfExprNode>(std::move(cond), std::move(trueCase),
                                      std::move(falseCase));
}

// forexpr ::= 'for' identifier '=' expr ',' expr (',' expr)? 'in' expression
static std::unique_ptr<ExprNode> parseForExpr() {
  getNextToken(); // eat the for.

  if (currentToken != lexer::tok_identifier)
    return log::logError("expected identifier after for");

  std::string idName = lexer::identifier;
  getNextToken(); // eat identifier.

  if (currentToken != '=')
    return log::logError("expected '=' after for");
  getNextToken(); // eat '='.

  auto start = parseExpr();
  if (!start)
    return nullptr;
  if (currentToken != ',')
    return log::logError("expected ',' after for start value");
  getNextToken();

  auto end = parseExpr();
  if (!end)
    return nullptr;

  // The step value is optional.
  std::unique_ptr<ExprNode> step;
  if (currentToken == ',') {
    getNextToken();
    step = parseExpr();
    if (!step)
      return nullptr;
  }

  if (currentToken != lexer::tok_in)
    return log::logError("expected 'in' after for");
  getNextToken(); // eat 'in'.

  auto body = parseExpr();
  if (!body)
    return nullptr;

  return std::make_unique<ForExprNode>(idName, std::move(start), std::move(end),
                                       std::move(step), std::move(body));
}

// varexpr ::= 'var' identifier ('=' expression)?
//                    (',' identifier ('=' expression)?)* 'in' expression
static std::unique_ptr<ExprNode> parseVarExpr() {
  getNextToken(); // eat the var.

  std::vector<std::pair<std::string, std::unique_ptr<ExprNode>>> varNames;

  // At leNode one variable name is required.
  if (currentToken != lexer::tok_identifier)
    return log::logError("expected identifier after var");

  while (true) {
    std::string Name = lexer::identifier;
    getNextToken(); // eat identifier.

    // Read the optional initializer.
    std::unique_ptr<ExprNode> init = nullptr;
    if (currentToken == '=') {
      getNextToken(); // eat the '='.

      init = parseExpr();
      if (!init)
        return nullptr;
    }

    varNames.push_back(std::make_pair(Name, std::move(init)));

    // End of var list, exit loop.
    if (currentToken != ',')
      break;
    getNextToken(); // eat the ','.

    if (currentToken != lexer::tok_identifier)
      return log::logError("expected identifier list after var");
  }

  // At this point, we have to have 'in'.
  if (currentToken != lexer::tok_in)
    return log::logError("expected 'in' keyword after 'var'");
  getNextToken(); // eat 'in'.

  auto body = parseExpr();
  if (!body)
    return nullptr;

  return std::make_unique<VarExprNode>(std::move(varNames), std::move(body));
}

// primary
//   ::= identifierexpr
//   ::= numberexpr
//   ::= parenexpr
//   ::= ifexpr
//   ::= forexpr
//   ::= varexpr
static std::unique_ptr<ExprNode> parsePrimary() {
  switch (currentToken) {
  default:
    return log::logError("unknown token when expecting an expression");
  case lexer::tok_identifier:
    return parseIdentifierExpr();
  case lexer::tok_number:
    return parseNumberExpr();
  case '(':
    return parseParenExpr();
  case lexer::tok_if:
    return parseIfExpr();
  case lexer::tok_for:
    return parseForExpr();
  case lexer::tok_var:
    return parseVarExpr();
  }
}

// unary
//   ::= primary
//   ::= '!' unary
static std::unique_ptr<ExprNode> parseUnary() {
  // If the current token is not an operator, it must be a primary expr.
  if (!isascii(currentToken) || currentToken == '(' || currentToken == ',')
    return parsePrimary();

  // If this is a unary operator, read it.
  int op = currentToken;
  getNextToken();
  if (auto operand = parseUnary())
    return std::make_unique<UnaryExprNode>(op, std::move(operand));
  return nullptr;
}

// binoprhs
//   ::= ('+' unary)*
static std::unique_ptr<ExprNode> parseBinOpRHS(int exprPrecedence,
                                              std::unique_ptr<ExprNode> lhs) {
  // If this is a binop, find its precedence.
  while (true) {
    int tokenPrecedence = getTokenPrecedence();

    // If this is a binop that binds at leNode as tightly as the current binop,
    // consume it, otherwise we are done.
    if (tokenPrecedence < exprPrecedence)
      return lhs;

    // Okay, we know this is a binop.
    int BinOp = currentToken;
    getNextToken(); // eat binop

    // Parse the unary expression after the binary operator.
    auto rhs = parseUnary();
    if (!rhs)
      return nullptr;

    // If BinOp binds less tightly with rhs than the operator after rhs, let
    // the pending operator take rhs as its lhs.
    int nextTokenPrecedence = getTokenPrecedence();
    if (tokenPrecedence < nextTokenPrecedence) {
      rhs = parseBinOpRHS(tokenPrecedence + 1, std::move(rhs));
      if (!rhs)
        return nullptr;
    }

    // Merge lhs/rhs.
    lhs = std::make_unique<BinaryExprNode>(BinOp, std::move(lhs), std::move(rhs));
  }
}

// expression
//   ::= unary binoprhs
//
static std::unique_ptr<ExprNode> parseExpr() {
  auto lhs = parseUnary();
  if (!lhs)
    return nullptr;

  return parseBinOpRHS(0, std::move(lhs));
}

// prototype
//   ::= id '(' id* ')'
//   ::= binary LETTER number? (id, id)
//   ::= unary LETTER (id)
static std::unique_ptr<PrototypeNode> parsePrototype() {
  std::string fnName;

  unsigned kind = 0; // 0 = identifier, 1 = unary, 2 = binary.
  unsigned binaryPrecedence = 30;

  switch (currentToken) {
  default:
    return log::logErrorP("Expected function name in prototype");
  case lexer::tok_identifier:
    fnName = lexer::identifier;
    kind = 0;
    getNextToken();
    break;
  case lexer::tok_unary:
    getNextToken();
    if (!isascii(currentToken))
      return log::logErrorP("Expected unary operator");
    fnName = "unary";
    fnName += (char)currentToken;
    kind = 1;
    getNextToken();
    break;
  case lexer::tok_binary:
    getNextToken();
    if (!isascii(currentToken))
      return log::logErrorP("Expected binary operator");
    fnName = "binary";
    fnName += (char)currentToken;
    kind = 2;
    getNextToken();

    // Read the precedence if present.
    if (currentToken == lexer::tok_number) {
      if (lexer::numValue < 1 || lexer::numValue > 100)
        return log::logErrorP("Invalid precedence: must be 1..100");
      binaryPrecedence = (unsigned)lexer::numValue;
      getNextToken();
    }
    break;
  }

  if (currentToken != '(')
    return log::logErrorP("Expected '(' in prototype");

  std::vector<std::string> argNames;
  while (getNextToken() == lexer::tok_identifier)
    argNames.push_back(lexer::identifier);
  if (currentToken != ')')
    return log::logErrorP("Expected ')' in prototype");

  // success.
  getNextToken(); // eat ')'.

  // Verify right number of names for operator.
  if (kind && argNames.size() != kind)
    return log::logErrorP("Invalid number of operands for operator");

  return std::make_unique<PrototypeNode>(fnName, argNames, kind != 0,
                                         binaryPrecedence);
}

// definition ::= 'def' prototype expression
static std::unique_ptr<FunctionNode> parseDefinition() {

  getNextToken(); // eat def.
  auto proto = parsePrototype();
  if (!proto)
    return nullptr;

  if (auto expr = parseExpr())
    return std::make_unique<FunctionNode>(std::move(proto), std::move(expr));
  return nullptr;
}

// toplevelexpr ::= expression
static std::unique_ptr<FunctionNode> parseTopLevelExpr() {
  if (auto expr = parseExpr()) {
    // Make an anonymous proto.
    auto proto = std::make_unique<PrototypeNode>("__anon_expr",
                                                 std::vector<std::string>());
    return std::make_unique<FunctionNode>(std::move(proto), std::move(expr));
  }
  return nullptr;
}

// external ::= 'extern' prototype
static std::unique_ptr<PrototypeNode> parseExtern() {
  getNextToken(); // eat extern.
  return parsePrototype();
}

}