#include "Lexer.h"
#include "llvm/Support/raw_ostream.h"
#include <cctype>
#include <cstdlib>

using namespace toy;

int Lexer::getNextChar() {
    if (!curPtr || *curPtr == 0) return EOF;
    char c = *curPtr++;
    if (c == '\n') {
        curLine++;
        curCol = 0;
    } else {
        curCol++;
    }
    return c;
}

int Lexer::getToken() {
  // Skip whitespace.
  while (isspace(lastChar))
    lastChar = getNextChar();

  // Identifier: [a-zA-Z][a-zA-Z0-9_]*
  if (isalpha(lastChar)) {
    identifierStr = (char)lastChar;
    while (isalnum((lastChar = getNextChar())) || lastChar == '_')
      identifierStr += (char)lastChar;

    if (identifierStr == "def")
      return tok_def;
    if (identifierStr == "var")
      return tok_var;
    if (identifierStr == "return")
      return tok_return;
    if (identifierStr == "print")
      return tok_print;
    return tok_identifier;
  }

  // Number: [0-9.]+
  if (isdigit(lastChar) || lastChar == '.') {
    std::string NumStr;
    do {
      NumStr += (char)lastChar;
      lastChar = getNextChar();
    } while (isdigit(lastChar) || lastChar == '.');

    numVal = strtod(NumStr.c_str(), 0);
    return tok_number;
  }

  // Comment until end of line.
  if (lastChar == '#') {
    do
      lastChar = getNextChar();
    while (lastChar != EOF && lastChar != '\n' && lastChar != '\r');

    if (lastChar != EOF)
      return getToken();
  }

  // Check for end of file.  Don't eat the EOF.
  if (lastChar == EOF)
    return tok_eof;

  // Otherwise, just return the character as its ascii value.
  int ThisChar = lastChar;
  lastChar = getNextChar();
  return ThisChar;
}
