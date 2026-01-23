#pragma once

#include <string>
#include <iostream>

namespace log {

inline std::unique_ptr<ast::ExprNode> logError(const std::string &msg) {
  fprintf(stderr, "Error: %s\n", msg.c_str());
  return nullptr;
}

inline std::unique_ptr<ast::PrototypeNode> logErrorP(const std::string &msg) {
  logError(msg);
  return nullptr;
}

inline llvm::Value *logErrorV(const std::string &msg) {
  logError(msg);
  return nullptr;
}

#define LOG_ENABLED false
#define LOG(msg) if constexpr (LOG_ENABLED) std::cout << __func__ << ": " << msg << "\n";

}