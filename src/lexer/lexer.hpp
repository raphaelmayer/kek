#pragma once

#include "token.hpp"
#include <fstream>
#include <iostream>
#include <string>

namespace lexer {

// inline to "act like a singleton"
inline std::string identifier; // Filled in if lexer::tok_identifier
inline double numValue;             // Filled in if lexer::tok_number

// getToken - Return the next token from standard input.
static int getToken(std::ifstream *in) {
  static int currentChar = ' ';
  // LOG(std::format("code: " << std::to_string(currentChar) <<", char: '" << (char)currentChar << "'"));
  // Skip any whitespace.
  while (isspace(currentChar)) {
    currentChar = in->get();
    // currentChar = getchar();
  }

  if (isalpha(currentChar)) { // identifier: [a-zA-Z][a-zA-Z0-9]*
    identifier = currentChar;
    // while (isalnum((currentChar = getchar()))) {
    while (isalnum((currentChar = in->get()))) {
      identifier += currentChar;
    }

    if (identifier == "def")
      return lexer::tok_def;
    if (identifier == "extern")
      return lexer::tok_extern;
    if (identifier == "if")
      return lexer::tok_if;
    if (identifier == "then")
      return lexer::tok_then;
    if (identifier == "else")
      return lexer::tok_else;
    if (identifier == "for")
      return lexer::tok_for;
    if (identifier == "in")
      return lexer::tok_in;
    if (identifier == "binary")
      return lexer::tok_binary;
    if (identifier == "unary")
      return lexer::tok_unary;
    if (identifier == "var")
      return lexer::tok_var;
    return lexer::tok_identifier;
  }

  if (isdigit(currentChar) || currentChar == '.') { // Number: [0-9.]+
    std::string numStr;
    do {
      numStr += currentChar;
      currentChar = in->get();
      // currentChar = getchar();
    } while (isdigit(currentChar) || currentChar == '.');

    numValue = strtod(numStr.c_str(), nullptr);
    return lexer::tok_number;
  }

  if (currentChar == '#') {
    // Comment until end of line.
    do {
      currentChar = in->get();
      // currentChar = getchar();
    }
    while (currentChar != EOF && currentChar != '\n' && currentChar != '\r');

    if (currentChar != EOF)
      return getToken(in);
  }

  // Check for end of file.  Don't eat the EOF.
  if (currentChar == EOF)
    return lexer::tok_eof;

  // Otherwise, just return the character as its ascii value.
  int tmp = currentChar;
  currentChar = in->get();
  // currentChar = getchar();
  return tmp;
}

}