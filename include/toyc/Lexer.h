#pragma once

#include "llvm/ADT/StringRef.h"
#include "toyc/Token.h"
#include <string>

namespace toy {
class Lexer {
public:
  Lexer(llvm::StringRef source) : source_(source) {}
  
  Token scan();

  llvm::StringRef getBuffer() const { return source_; }

  /// Helper to calculate line and column for a given location in the buffer
  /// This is "lazy evaluation" as requested.
  static void getLineCol(llvm::StringRef buffer, const char *location, int &line, int &col);

private:
  char peek() const;
  char advance();
  void skipWhitespace();
  
  Token scanIdentifier();
  Token scanNumber();
  Token scanString();

  Token makeToken(TokenKind kind, llvm::StringRef text);

  llvm::StringRef source_;
  size_t cursor_ = 0;
};
} // namespace toy
