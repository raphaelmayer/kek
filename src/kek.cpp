#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/LegacyPassManager.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Target/TargetMachine.h"
#include "llvm/Target/TargetOptions.h"
#include "llvm/TargetParser/Host.h"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "lexer/token.hpp"
#include "lexer/lexer.hpp"

using namespace llvm;
using namespace llvm::sys;

#include "ast/BinaryExprNode.hpp"
#include "ast/CallExprNode.hpp"
#include "ast/ExprNode.hpp"
#include "ast/ForExprNode.hpp"
#include "ast/FunctionNode.hpp"
#include "ast/IfExprNode.hpp"
#include "ast/NumberExprNode.hpp"
#include "ast/PrototypeNode.hpp"
#include "ast/UnaryExprNode.hpp"
#include "ast/VarExprNode.hpp"
#include "ast/VariableExprNode.hpp"

using namespace ast;

#include "codegen.hpp"

//===----------------------------------------------------------------------===//
// Parser
//===----------------------------------------------------------------------===//

#include "parser/parser.hpp"
#include <fstream>

// /// CurTok/getNextToken - Provide a simple token buffer.  CurTok is the current
// /// token the parser is looking at.  getNextToken reads another token from the
// /// lexer and updates CurTok with its results.
// static int CurTok;
// static int getNextToken() { return CurTok = gettok(); }
static std::ifstream *in;
static int getNextToken() { 
  CurTok = gettok(in);
  std::cout << "Token: " << CurTok << "\n";
  return CurTok;
}
// static int getNextToken(const std::ifstream& in) { CurTok = in.get(); }

// /// BinopPrecedence - This holds the precedence for each binary operator that is
// /// defined.
// static std::map<char, int> BinopPrecedence;

/// GetTokPrecedence - Get the precedence of the pending binary operator token.
static int GetTokPrecedence() {
  if (!isascii(CurTok))
    return -1;

  // Make sure it's a declared binop.
  int TokPrec = BinopPrecedence[CurTok];
  if (TokPrec <= 0)
    return -1;
  return TokPrec;
}

static std::unique_ptr<ExprNode> ParseExpression();

/// numberexpr ::= number
static std::unique_ptr<ExprNode> ParseNumberExpr() {
  auto Result = std::make_unique<NumberExprNode>(NumVal);
  getNextToken(); // consume the number
  return std::move(Result);
}

/// parenexpr ::= '(' expression ')'
static std::unique_ptr<ExprNode> ParseParenExpr() {
  getNextToken(); // eat (.
  auto V = ParseExpression();
  if (!V)
    return nullptr;

  if (CurTok != ')')
    return LogError("expected ')'");
  getNextToken(); // eat ).
  return V;
}

/// identifierexpr
///   ::= identifier
///   ::= identifier '(' expression* ')'
static std::unique_ptr<ExprNode> ParseIdentifierExpr() {
  std::string IdName = IdentifierStr;

  getNextToken(); // eat identifier.

  if (CurTok != '(') // Simple variable ref.
    return std::make_unique<VariableExprNode>(IdName);

  // Call.
  getNextToken(); // eat (
  std::vector<std::unique_ptr<ExprNode>> Args;
  if (CurTok != ')') {
    while (true) {
      if (auto Arg = ParseExpression())
        Args.push_back(std::move(Arg));
      else
        return nullptr;

      if (CurTok == ')')
        break;

      if (CurTok != ',')
        return LogError("Expected ')' or ',' in argument list");
      getNextToken();
    }
  }

  // Eat the ')'.
  getNextToken();

  return std::make_unique<CallExprNode>(IdName, std::move(Args));
}

/// ifexpr ::= 'if' expression 'then' expression 'else' expression
static std::unique_ptr<ExprNode> ParseIfExpr() {
  getNextToken(); // eat the if.

  // condition.
  auto Cond = ParseExpression();
  if (!Cond)
    return nullptr;

  if (CurTok != tok_then)
    return LogError("expected then");
  getNextToken(); // eat the then

  auto Then = ParseExpression();
  if (!Then)
    return nullptr;

  if (CurTok != tok_else)
    return LogError("expected else");

  getNextToken();

  auto Else = ParseExpression();
  if (!Else)
    return nullptr;

  return std::make_unique<IfExprNode>(std::move(Cond), std::move(Then),
                                      std::move(Else));
}

/// forexpr ::= 'for' identifier '=' expr ',' expr (',' expr)? 'in' expression
static std::unique_ptr<ExprNode> ParseForExpr() {
  getNextToken(); // eat the for.

  if (CurTok != tok_identifier)
    return LogError("expected identifier after for");

  std::string IdName = IdentifierStr;
  getNextToken(); // eat identifier.

  if (CurTok != '=')
    return LogError("expected '=' after for");
  getNextToken(); // eat '='.

  auto Start = ParseExpression();
  if (!Start)
    return nullptr;
  if (CurTok != ',')
    return LogError("expected ',' after for start value");
  getNextToken();

  auto End = ParseExpression();
  if (!End)
    return nullptr;

  // The step value is optional.
  std::unique_ptr<ExprNode> Step;
  if (CurTok == ',') {
    getNextToken();
    Step = ParseExpression();
    if (!Step)
      return nullptr;
  }

  if (CurTok != tok_in)
    return LogError("expected 'in' after for");
  getNextToken(); // eat 'in'.

  auto Body = ParseExpression();
  if (!Body)
    return nullptr;

  return std::make_unique<ForExprNode>(IdName, std::move(Start), std::move(End),
                                       std::move(Step), std::move(Body));
}

/// varexpr ::= 'var' identifier ('=' expression)?
//                    (',' identifier ('=' expression)?)* 'in' expression
static std::unique_ptr<ExprNode> ParseVarExpr() {
  getNextToken(); // eat the var.

  std::vector<std::pair<std::string, std::unique_ptr<ExprNode>>> VarNames;

  // At leNode one variable name is required.
  if (CurTok != tok_identifier)
    return LogError("expected identifier after var");

  while (true) {
    std::string Name = IdentifierStr;
    getNextToken(); // eat identifier.

    // Read the optional initializer.
    std::unique_ptr<ExprNode> Init = nullptr;
    if (CurTok == '=') {
      getNextToken(); // eat the '='.

      Init = ParseExpression();
      if (!Init)
        return nullptr;
    }

    VarNames.push_back(std::make_pair(Name, std::move(Init)));

    // End of var list, exit loop.
    if (CurTok != ',')
      break;
    getNextToken(); // eat the ','.

    if (CurTok != tok_identifier)
      return LogError("expected identifier list after var");
  }

  // At this point, we have to have 'in'.
  if (CurTok != tok_in)
    return LogError("expected 'in' keyword after 'var'");
  getNextToken(); // eat 'in'.

  auto Body = ParseExpression();
  if (!Body)
    return nullptr;

  return std::make_unique<VarExprNode>(std::move(VarNames), std::move(Body));
}

/// primary
///   ::= identifierexpr
///   ::= numberexpr
///   ::= parenexpr
///   ::= ifexpr
///   ::= forexpr
///   ::= varexpr
static std::unique_ptr<ExprNode> ParsePrimary() {
  switch (CurTok) {
  default:
    return LogError("unknown token when expecting an expression");
  case tok_identifier:
    return ParseIdentifierExpr();
  case tok_number:
    return ParseNumberExpr();
  case '(':
    return ParseParenExpr();
  case tok_if:
    return ParseIfExpr();
  case tok_for:
    return ParseForExpr();
  case tok_var:
    return ParseVarExpr();
  }
}

/// unary
///   ::= primary
///   ::= '!' unary
static std::unique_ptr<ExprNode> ParseUnary() {
  // If the current token is not an operator, it must be a primary expr.
  if (!isascii(CurTok) || CurTok == '(' || CurTok == ',')
    return ParsePrimary();

  // If this is a unary operator, read it.
  int Opc = CurTok;
  getNextToken();
  if (auto Operand = ParseUnary())
    return std::make_unique<UnaryExprNode>(Opc, std::move(Operand));
  return nullptr;
}

/// binoprhs
///   ::= ('+' unary)*
static std::unique_ptr<ExprNode> ParseBinOpRHS(int ExprPrec,
                                              std::unique_ptr<ExprNode> LHS) {
  // If this is a binop, find its precedence.
  while (true) {
    int TokPrec = GetTokPrecedence();

    // If this is a binop that binds at leNode as tightly as the current binop,
    // consume it, otherwise we are done.
    if (TokPrec < ExprPrec)
      return LHS;

    // Okay, we know this is a binop.
    int BinOp = CurTok;
    getNextToken(); // eat binop

    // Parse the unary expression after the binary operator.
    auto RHS = ParseUnary();
    if (!RHS)
      return nullptr;

    // If BinOp binds less tightly with RHS than the operator after RHS, let
    // the pending operator take RHS as its LHS.
    int NextPrec = GetTokPrecedence();
    if (TokPrec < NextPrec) {
      RHS = ParseBinOpRHS(TokPrec + 1, std::move(RHS));
      if (!RHS)
        return nullptr;
    }

    // Merge LHS/RHS.
    LHS =
        std::make_unique<BinaryExprNode>(BinOp, std::move(LHS), std::move(RHS));
  }
}

/// expression
///   ::= unary binoprhs
///
static std::unique_ptr<ExprNode> ParseExpression() {
  auto LHS = ParseUnary();
  if (!LHS)
    return nullptr;

  return ParseBinOpRHS(0, std::move(LHS));
}

/// prototype
///   ::= id '(' id* ')'
///   ::= binary LETTER number? (id, id)
///   ::= unary LETTER (id)
static std::unique_ptr<PrototypeNode> ParsePrototype() {
  std::string FnName;

  unsigned Kind = 0; // 0 = identifier, 1 = unary, 2 = binary.
  unsigned BinaryPrecedence = 30;

  switch (CurTok) {
  default:
    return LogErrorP("Expected function name in prototype");
  case tok_identifier:
    FnName = IdentifierStr;
    Kind = 0;
    getNextToken();
    break;
  case tok_unary:
    getNextToken();
    if (!isascii(CurTok))
      return LogErrorP("Expected unary operator");
    FnName = "unary";
    FnName += (char)CurTok;
    Kind = 1;
    getNextToken();
    break;
  case tok_binary:
    getNextToken();
    if (!isascii(CurTok))
      return LogErrorP("Expected binary operator");
    FnName = "binary";
    FnName += (char)CurTok;
    Kind = 2;
    getNextToken();

    // Read the precedence if present.
    if (CurTok == tok_number) {
      if (NumVal < 1 || NumVal > 100)
        return LogErrorP("Invalid precedence: must be 1..100");
      BinaryPrecedence = (unsigned)NumVal;
      getNextToken();
    }
    break;
  }

  if (CurTok != '(')
    return LogErrorP("Expected '(' in prototype");

  std::vector<std::string> ArgNames;
  while (getNextToken() == tok_identifier)
    ArgNames.push_back(IdentifierStr);
  if (CurTok != ')')
    return LogErrorP("Expected ')' in prototype");

  // success.
  getNextToken(); // eat ')'.

  // Verify right number of names for operator.
  if (Kind && ArgNames.size() != Kind)
    return LogErrorP("Invalid number of operands for operator");

  return std::make_unique<PrototypeNode>(FnName, ArgNames, Kind != 0,
                                         BinaryPrecedence);
}

/// definition ::= 'def' prototype expression
static std::unique_ptr<FunctionNode> ParseDefinition() {
      std::cout << "ParseDefinition\n";

  getNextToken(); // eat def.
  auto Proto = ParsePrototype();
  if (!Proto)
    return nullptr;

  if (auto E = ParseExpression())
    return std::make_unique<FunctionNode>(std::move(Proto), std::move(E));
  return nullptr;
}

/// toplevelexpr ::= expression
static std::unique_ptr<FunctionNode> ParseTopLevelExpr() {
  if (auto E = ParseExpression()) {
    // Make an anonymous proto.
    auto Proto = std::make_unique<PrototypeNode>("__anon_expr",
                                                 std::vector<std::string>());
    return std::make_unique<FunctionNode>(std::move(Proto), std::move(E));
  }
  return nullptr;
}

/// external ::= 'extern' prototype
static std::unique_ptr<PrototypeNode> ParseExtern() {
  getNextToken(); // eat extern.
  return ParsePrototype();
}

//===----------------------------------------------------------------------===//
// Top-Level parsing and JIT Driver
//===----------------------------------------------------------------------===//

static void HandleDefinition() {
  if (auto FnNode = ParseDefinition()) {
    if (auto *FnIR = FnNode->codegen()) {
      fprintf(stderr, "Read function definition:");
      FnIR->print(errs());
      fprintf(stderr, "\n");
    }
  } else {
    // Skip token for error recovery.
    getNextToken();
  }
}

static void HandleExtern() {
  if (auto ProtoNode = ParseExtern()) {
    if (auto *FnIR = ProtoNode->codegen()) {
      fprintf(stderr, "Read extern: ");
      FnIR->print(errs());
      fprintf(stderr, "\n");
      FunctionProtos[ProtoNode->getName()] = std::move(ProtoNode);
    }
  } else {
    // Skip token for error recovery.
    getNextToken();
  }
}

static void HandleTopLevelExpression() {
  // Evaluate a top-level expression into an anonymous function.
  if (auto FnNode = ParseTopLevelExpr()) {
    FnNode->codegen();
  } else {
    // Skip token for error recovery.
    getNextToken();
  }
}
#include <iostream>
/// top ::= definition | external | expression | ';'
static void MainLoop() {
  while (true) {
    std::cout<<"main ";
    switch (CurTok) {
    case tok_eof:
      std::cout << "mleof\n";
      return;
    case ';': // ignore top-level semicolons.
      std::cout << "ml;\n";
      getNextToken();
      break;
    case tok_def:
      std::cout << "mld\n";
      HandleDefinition();
      break;
    case tok_extern:
      std::cout << "mle\n";
      HandleExtern();
      break;
    default:
      std::cout << "ml\n";
      HandleTopLevelExpression();
      break;
    }
  }
}

//===----------------------------------------------------------------------===//
// "Library" functions that can be "extern'd" from user code.
//===----------------------------------------------------------------------===//

// #ifdef _WIN32
// #define DLLEXPORT __declspec(dllexport)
// #else
// #define DLLEXPORT
// #endif

// /// putchard - putchar that takes a double and returns 0.
// extern "C" DLLEXPORT double putchard(double X) {
//   fputc((char)X, stderr);
//   return 0;
// }

// /// printd - printf that takes a double prints it as "%f\n", returning 0.
// extern "C" DLLEXPORT double printd(double X) {
//   fprintf(stderr, "%f\n", X);
//   return 0;
// }

//===----------------------------------------------------------------------===//
// Main driver code.
//===----------------------------------------------------------------------===//

#include <fstream>
#include <iostream>

int main(int argc, char* argv[])
{
  // Printing the count of command-line arguments.
  std::cout << "Number of arguments: " << argc << "\n";

  // Iterating through each argument and print its index and value.
  for (int i = 0; i < argc; i++) {
    std::cout << "Argument " << i << ": " << argv[i] << "\n";
  }

  if (argc < 2) {
    std::cout << "No source file\n";
    return 1;
  }

  const std::string& path = argv[1];
  std::ifstream file(path);
  in = &file;

  // if (!file.is_open()) {
  if (!in->is_open()) {
    std::cout << "Failed to open file " << path << "\n";
    return 1;
  }
  // Install standard binary operators.
  // 1 is lowest precedence.
  BinopPrecedence['<'] = 10;
  BinopPrecedence['+'] = 20;
  BinopPrecedence['-'] = 20;
  BinopPrecedence['*'] = 40; // highest.

  InitializeModuleAndPassManager();
  
  getNextToken();
  MainLoop();

  return 0;
}

// int main() {
//   // Install standard binary operators.
//   // 1 is lowest precedence.
//   BinopPrecedence['<'] = 10;
//   BinopPrecedence['+'] = 20;
//   BinopPrecedence['-'] = 20;
//   BinopPrecedence['*'] = 40; // highest.

//   // Prime the first token.
//   fprintf(stderr, "ready> ");
//   getNextToken();

//   InitializeModuleAndPassManager();

//   // Run the main "interpreter loop" now.
//   MainLoop();

//   // Initialize the target registry etc.
//   InitializeAllTargetInfos();
//   InitializeAllTargets();
//   InitializeAllTargetMCs();
//   InitializeAllAsmParsers();
//   InitializeAllAsmPrinters();

//   auto TargetTriple = sys::getDefaultTargetTriple();
//   TheModule->setTargetTriple(TargetTriple);

//   std::string Error;
//   auto Target = TargetRegistry::lookupTarget(TargetTriple, Error);

//   // Print an error and exit if we couldn't find the requested target.
//   // This generally occurs if we've forgotten to initialise the
//   // TargetRegistry or we have a bogus target triple.
//   if (!Target) {
//     errs() << Error;
//     return 1;
//   }

//   auto CPU = "generic";
//   auto Features = "";

//   TargetOptions opt;
//   auto TheTargetMachine = Target->createTargetMachine(
//       TargetTriple, CPU, Features, opt, Reloc::PIC_);

//   TheModule->setDataLayout(TheTargetMachine->createDataLayout());

//   auto Filename = "output.o";
//   std::error_code EC;
//   raw_fd_ostream dest(Filename, EC, sys::fs::OF_None);

//   if (EC) {
//     errs() << "Could not open file: " << EC.message();
//     return 1;
//   }

//   legacy::PassManager pass;
//   auto FileType = CodeGenFileType::ObjectFile;

//   if (TheTargetMachine->addPassesToEmitFile(pass, dest, nullptr, FileType)) {
//     errs() << "TheTargetMachine can't emit a file of this type";
//     return 1;
//   }

//   pass.run(*TheModule);
//   dest.flush();

//   outs() << "Wrote " << Filename << "\n";

//   return 0;
// }