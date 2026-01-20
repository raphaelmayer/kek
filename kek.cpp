#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace llvm;

//===----------------------------------------------------------------------===//
// Lexer
//===----------------------------------------------------------------------===//

// The lexer returns tokens [0-255] if it is an unknown character, otherwise one
// of these for known things.
enum Token {
  tok_eof = -1,

  // commands
  tok_def = -2,
  tok_extern = -3,

  // primary
  tok_identifier = -4,
  tok_number = -5
};

static std::string identifierStr; // Filled in if tok_identifier
static double numVal;             // Filled in if tok_number

/// getToken - Return the next token from standard input.
static int getToken() {
  static int lastChar = ' ';

  // Skip any whitespace.
  while (isspace(lastChar))
    lastChar = getchar();

  if (isalpha(lastChar)) { // identifier: [a-zA-Z][a-zA-Z0-9]*
    identifierStr = lastChar;
    while (isalnum((lastChar = getchar())))
      identifierStr += lastChar;

    if (identifierStr == "def")
      return tok_def;
    if (identifierStr == "extern")
      return tok_extern;
    return tok_identifier;
  }

  if (isdigit(lastChar) || lastChar == '.') { // Number: [0-9.]+
    std::string numStr;
    do {
      numStr += lastChar;
      lastChar = getchar();
    } while (isdigit(lastChar) || lastChar == '.');

    numVal = strtod(numStr.c_str(), nullptr);
    return tok_number;
  }

  if (lastChar == '#') {
    // Comment until end of line.
    do
      lastChar = getchar();
    while (lastChar != EOF && lastChar != '\n' && lastChar != '\r');

    if (lastChar != EOF)
      return getToken();
  }

  // Check for end of file.  Don't eat the EOF.
  if (lastChar == EOF)
    return tok_eof;

  // Otherwise, just return the character as its ascii value.
  int thisChar = lastChar;
  lastChar = getchar();
  return thisChar;
}

//===----------------------------------------------------------------------===//
// Abstract Syntax Tree (aka Parse Tree)
//===----------------------------------------------------------------------===//

namespace {

/// ExprNode - Base class for all expression nodes.
class ExprNode {
public:
  virtual ~ExprNode() = default;

  virtual Value *codegen() = 0;
};

/// NumberExprNode - Expression class for numeric literals like "1.0".
class NumberExprNode : public ExprNode {
  double val;

public:
  NumberExprNode(double val) : val(val) {}

  Value *codegen() override;
};

/// VariableExprNode - Expression class for referencing a variable, like "a".
class VariableExprNode : public ExprNode {
  std::string name;

public:
  VariableExprNode(const std::string &name) : name(name) {}

  Value *codegen() override;
};

/// BinaryExprNode - Expression class for a binary operator.
class BinaryExprNode : public ExprNode {
  char op;
  std::unique_ptr<ExprNode> lhs, rhs;

public:
  BinaryExprNode(char op, std::unique_ptr<ExprNode> lhs,
                std::unique_ptr<ExprNode> rhs)
      : op(op), lhs(std::move(lhs)), rhs(std::move(rhs)) {}

  Value *codegen() override;
};

/// CallExprNode - Expression class for function calls.
class CallExprNode : public ExprNode {
  std::string callee;
  std::vector<std::unique_ptr<ExprNode>> args;

public:
  CallExprNode(const std::string &callee,
              std::vector<std::unique_ptr<ExprNode>> args)
      : callee(callee), args(std::move(args)) {}

  Value *codegen() override;
};

/// PrototypeNode - This class represents the "prototype" for a function,
/// which captures its name, and its argument names (thus implicitly the number
/// of arguments the function takes).
class PrototypeNode {
  std::string name;
  std::vector<std::string> args;

public:
  PrototypeNode(const std::string &name, std::vector<std::string> args)
      : name(name), args(std::move(args)) {}

  Function *codegen();
  const std::string &getName() const { return name; }
};

/// FunctionNode - This class represents a function definition itself.
class FunctionNode {
  std::unique_ptr<PrototypeNode> proto;
  std::unique_ptr<ExprNode> body;

public:
  FunctionNode(std::unique_ptr<PrototypeNode> proto,
              std::unique_ptr<ExprNode> body)
      : proto(std::move(proto)), body(std::move(body)) {}

  Function *codegen();
};

} // end anonymous namespace

//===----------------------------------------------------------------------===//
// Parser
//===----------------------------------------------------------------------===//

/// currentToken/getNextToken - Provide a simple token buffer.  currentToken is the current
/// token the parser is looking at.  getNextToken reads another token from the
/// lexer and updates currentToken with its results.
static int currentToken;
static int getNextToken() { return currentToken = getToken(); }

/// binaryOpPrecedence - This holds the precedence for each binary operator that is
/// defined.
static std::map<char, int> binaryOpPrecedence;

/// getTokenPrecedence - Get the precedence of the pending binary operator token.
static int getTokenPrecedence() {
  if (!isascii(currentToken))
    return -1;

  // Make sure it's a declared binop.
  int tokenPrecedence = binaryOpPrecedence[currentToken];
  if (tokenPrecedence <= 0)
    return -1;
  return tokenPrecedence;
}

/// logError* - These are little helper functions for error handling.
std::unique_ptr<ExprNode> logError(const char *str) {
  fprintf(stderr, "Error: %s\n", str);
  return nullptr;
}

std::unique_ptr<PrototypeNode> logErrorP(const char *str) {
  logError(str);
  return nullptr;
}

static std::unique_ptr<ExprNode> parseExpr();

/// numberexpr ::= number
static std::unique_ptr<ExprNode> parseNumberExpr() {
  auto result = std::make_unique<NumberExprNode>(numVal);
  getNextToken(); // consume the number
  return std::move(result);
}

/// parenexpr ::= '(' expression ')'
static std::unique_ptr<ExprNode> parseParenExpr() {
  getNextToken(); // eat (.
  auto v = parseExpr();
  if (!v)
    return nullptr;

  if (currentToken != ')')
    return logError("expected ')'");
  getNextToken(); // eat ).
  return v;
}

/// identifierexpr
///   ::= identifier
///   ::= identifier '(' expression* ')'
static std::unique_ptr<ExprNode> parseIdentifierExpr() {
  std::string idName = identifierStr;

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
        return logError("Expected ')' or ',' in argument list");
      getNextToken();
    }
  }

  // Eat the ')'.
  getNextToken();

  return std::make_unique<CallExprNode>(idName, std::move(args));
}

/// primary
///   ::= identifierexpr
///   ::= numberexpr
///   ::= parenexpr
static std::unique_ptr<ExprNode> parsePrimary() {
  switch (currentToken) {
  default:
    return logError("unknown token when expecting an expression");
  case tok_identifier:
    return parseIdentifierExpr();
  case tok_number:
    return parseNumberExpr();
  case '(':
    return parseParenExpr();
  }
}

/// binoprhs
///   ::= ('+' primary)*
static std::unique_ptr<ExprNode> parseBinaryOpRhs(int exprPrecedence,
                                              std::unique_ptr<ExprNode> lhs) {
  // If this is a binop, find its precedence.
  while (true) {
    int tokenPrecedence = getTokenPrecedence();

    // If this is a binop that binds at least as tightly as the current binop,
    // consume it, otherwise we are done.
    if (tokenPrecedence < exprPrecedence)
      return lhs;

    // Okay, we know this is a binop.
    int binaryOp = currentToken;
    getNextToken(); // eat binop

    // Parse the primary expression after the binary operator.
    auto rhs = parsePrimary();
    if (!rhs)
      return nullptr;

    // If binaryOp binds less tightly with rhs than the operator after rhs, let
    // the pending operator take rhs as its lhs.
    int nextPrecedence = getTokenPrecedence();
    if (tokenPrecedence < nextPrecedence) {
      rhs = parseBinaryOpRhs(tokenPrecedence + 1, std::move(rhs));
      if (!rhs)
        return nullptr;
    }

    // Merge lhs/rhs.
    lhs =
        std::make_unique<BinaryExprNode>(binaryOp, std::move(lhs), std::move(rhs));
  }
}

/// expression
///   ::= primary binoprhs
///
static std::unique_ptr<ExprNode> parseExpr() {
  auto lhs = parsePrimary();
  if (!lhs)
    return nullptr;

  return parseBinaryOpRhs(0, std::move(lhs));
}

/// prototype
///   ::= id '(' id* ')'
static std::unique_ptr<PrototypeNode> parsePrototype() {
  if (currentToken != tok_identifier)
    return logErrorP("Expected function name in prototype");

  std::string fnName = identifierStr;
  getNextToken();

  if (currentToken != '(')
    return logErrorP("Expected '(' in prototype");

  std::vector<std::string> argNames;
  while (getNextToken() == tok_identifier)
    argNames.push_back(identifierStr);
  if (currentToken != ')')
    return logErrorP("Expected ')' in prototype");

  // success.
  getNextToken(); // eat ')'.

  return std::make_unique<PrototypeNode>(fnName, std::move(argNames));
}

/// definition ::= 'def' prototype expression
static std::unique_ptr<FunctionNode> parseDefinition() {
  getNextToken(); // eat def.
  auto proto = parsePrototype();
  if (!proto)
    return nullptr;

  if (auto expr = parseExpr())
    return std::make_unique<FunctionNode>(std::move(proto), std::move(expr));
  return nullptr;
}

/// toplevelexpr ::= expression
static std::unique_ptr<FunctionNode> parseTopLevelExpr() {
  if (auto expr = parseExpr()) {
    // Make an anonymous proto.
    auto proto = std::make_unique<PrototypeNode>("__anon_expr",
                                                 std::vector<std::string>());
    return std::make_unique<FunctionNode>(std::move(proto), std::move(expr));
  }
  return nullptr;
}

/// external ::= 'extern' prototype
static std::unique_ptr<PrototypeNode> parseExtern() {
  getNextToken(); // eat extern.
  return parsePrototype();
}

//===----------------------------------------------------------------------===//
// Code Generation
//===----------------------------------------------------------------------===//

static std::unique_ptr<LLVMContext> TheContext;
static std::unique_ptr<Module> TheModule;
static std::unique_ptr<IRBuilder<>> Builder;
static std::map<std::string, Value *> NamedValues;

Value *logErrorV(const char *str) {
  logError(str);
  return nullptr;
}

Value *NumberExprNode::codegen() {
  return ConstantFP::get(*TheContext, APFloat(val));
}

Value *VariableExprNode::codegen() {
  // Look this variable up in the function.
  Value *v = NamedValues[name];
  if (!v)
    return logErrorV("Unknown variable name");
  return v;
}

Value *BinaryExprNode::codegen() {
  Value *l = lhs->codegen();
  Value *r = rhs->codegen();
  if (!l || !r)
    return nullptr;

  switch (op) {
  case '+':
    return Builder->CreateFAdd(l, r, "addtmp");
  case '-':
    return Builder->CreateFSub(l, r, "subtmp");
  case '*':
    return Builder->CreateFMul(l, r, "multmp");
  case '<':
    l = Builder->CreateFCmpULT(l, r, "cmptmp");
    // Convert bool 0/1 to double 0.0/1.0
    return Builder->CreateUIToFP(l, Type::getDoubleTy(*TheContext), "booltmp");
  default:
    return logErrorV("invalid binary operator");
  }
}

Value *CallExprNode::codegen() {
  // Look up the name in the global module table.
  Function *calleeF = TheModule->getFunction(callee);
  if (!calleeF)
    return logErrorV("Unknown function referenced");

  // If argument mismatch error.
  if (calleeF->arg_size() != args.size())
    return logErrorV("Incorrect # arguments passed");

  std::vector<Value *> argsv;
  for (unsigned i = 0, expr = args.size(); i != expr; ++i) {
    argsv.push_back(args[i]->codegen());
    if (!argsv.back())
      return nullptr;
  }

  return Builder->CreateCall(calleeF, argsv, "calltmp");
}

Function *PrototypeNode::codegen() {
  // Make the function type:  double(double,double) etc.
  std::vector<Type *> Doubles(args.size(), Type::getDoubleTy(*TheContext));
  FunctionType *fntype =
      FunctionType::get(Type::getDoubleTy(*TheContext), Doubles, false);

  Function *fnsig =
      Function::Create(fntype, Function::ExternalLinkage, name, TheModule.get());

  // Set names for all arguments.
  unsigned i = 0;
  for (auto &arg : fnsig->args())
    arg.setName(args[i++]);

  return fnsig;
}

Function *FunctionNode::codegen() {
  // First, check for an existing function from a previous 'extern' declaration.
  Function *fn = TheModule->getFunction(proto->getName());

  if (!fn)
    fn = proto->codegen();

  if (!fn)
    return nullptr;

  // Create a new basic block to start insertion into.
  BasicBlock *bb = BasicBlock::Create(*TheContext, "entry", fn);
  Builder->SetInsertPoint(bb);

  // Record the function arguments in the NamedValues map.
  NamedValues.clear();
  for (auto &arg : fn->args())
    NamedValues[std::string(arg.getName())] = &arg;

  if (Value *retVal = body->codegen()) {
    // Finish off the function.
    Builder->CreateRet(retVal);

    // Validate the generated code, checking for consistency.
    verifyFunction(*fn);

    return fn;
  }

  // Error reading body, remove function.
  fn->eraseFromParent();
  return nullptr;
}

//===----------------------------------------------------------------------===//
// Top-Level parsing and JIT Driver
//===----------------------------------------------------------------------===//

static void initModule() {
  // Open a new context and module.
  TheContext = std::make_unique<LLVMContext>();
  TheModule = std::make_unique<Module>("my kekish jit", *TheContext);

  // Create a new builder for the module.
  Builder = std::make_unique<IRBuilder<>>(*TheContext);
}

static void handleDefinition() {
  if (auto fnNode = parseDefinition()) {
    if (auto *fnIR = fnNode->codegen()) {
      fprintf(stderr, "Read function definition:");
      fnIR->print(errs());
      fprintf(stderr, "\n");
    }
  } else {
    // Skip token for error recovery.
    getNextToken();
  }
}

static void handleExtern() {
  if (auto protoNode = parseExtern()) {
    if (auto *fnIR = protoNode->codegen()) {
      fprintf(stderr, "Read extern: ");
      fnIR->print(errs());
      fprintf(stderr, "\n");
    }
  } else {
    // Skip token for error recovery.
    getNextToken();
  }
}

static void handleTopLevelExpression() {
  // Evaluate a top-level expression into an anonymous function.
  if (auto fnNode = parseTopLevelExpr()) {
    if (auto *fnIR = fnNode->codegen()) {
      fprintf(stderr, "Read top-level expression:");
      fnIR->print(errs());
      fprintf(stderr, "\n");

      // Remove the anonymous expression.
      fnIR->eraseFromParent();
    }
  } else {
    // Skip token for error recovery.
    getNextToken();
  }
}

/// top ::= definition | external | expression | ';'
static void mainLoop() {
  while (true) {
    fprintf(stderr, "ready> ");
    switch (currentToken) {
    case tok_eof:
      return;
    case ';': // ignore top-level semicolons.
      getNextToken();
      break;
    case tok_def:
      handleDefinition();
      break;
    case tok_extern:
      handleExtern();
      break;
    default:
      handleTopLevelExpression();
      break;
    }
  }
}

//===----------------------------------------------------------------------===//
// Main driver code.
//===----------------------------------------------------------------------===//

int main() {
  // Install standard binary operators.
  // 1 is lowest precedence.
  binaryOpPrecedence['<'] = 10;
  binaryOpPrecedence['+'] = 20;
  binaryOpPrecedence['-'] = 20;
  binaryOpPrecedence['*'] = 40; // highest.

  // Prime the first token.
  fprintf(stderr, "ready> ");
  getNextToken();

  // Make the module, which holds all the code.
  initModule();

  // Run the main "interpreter loop" now.
  mainLoop();

  // Print out all of the generated code.
  TheModule->print(errs(), nullptr);

  return 0;
}

// Make this work:
// extern foo(a);     # ok, defines foo.
// def foo(b) b;      # Error: Unknown variable name. (decl using 'a' takes precedence).

// Usage:
// clang++-18 -g -O3 kek.cpp `llvm-config-18 --cxxflags --ldflags --system-libs --libs core` -o kek
// ./kek
// ready> def foo(a b) a - (b * a) * a
