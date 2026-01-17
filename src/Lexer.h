#ifndef TOYC_LEXER_H
#define TOYC_LEXER_H

#include "llvm/ADT/StringRef.h"
#include <memory>
#include <string>

namespace toy {

/// Structure definition a location in a file.
struct Location {
  std::shared_ptr<std::string> file; /// < filename.
  int line;                          /// < line number.
  int col;                           /// < column number.
};

// List of Token returned by the lexer.
enum Token : int {
  tok_semicolon = ';',
  tok_parenthese_open = '(',
  tok_parenthese_close = ')',
  tok_bracket_open = '[',
  tok_bracket_close = ']',
  tok_sbrace_open = '{',
  tok_sbrace_close = '}',

  tok_eof = -1,

  // commands
  tok_return = -2,
  tok_var = -3,
  tok_def = -4,
  tok_print = -5,

  // primary
  tok_identifier = -6,
  tok_number = -7,
};

/// The Lexer is a simple function that returns the next token from the input.
class Lexer {
  std::string filename;
  std::string buffer;
  const char *curPtr;
  int lastChar;
  
  // identifierStr: Filled in if tok_identifier
  std::string identifierStr;
  // numVal: Filled in if tok_number
  double numVal;
  
  // Track location
  int curLine = 1;
  int curCol = 0;
  
public:
  Lexer(std::string filename) : filename(std::move(filename)) {}
  
  // Initialize buffer
  void init(std::string buffer) {
      this->buffer = std::move(buffer);
      this->curPtr = this->buffer.c_str();
      this->lastChar = ' '; // Prime with space
  }

  /// getNextToken - Return the next token from standard input.
  int getToken();

  /// Getters for value
  llvm::StringRef getId() { return identifierStr; }
  double getValue() { return numVal; }
  
  /// Helper to get current location
  Location getLoc() {
      return Location{std::make_shared<std::string>(filename), curLine, curCol};
  }
  
  int getLine() const { return curLine; }
  int getCol() const { return curCol; }

private:
  int getNextChar();
};

} // namespace toy

#endif // TOYC_LEXER_H
