#include "toyc/Lexer.h"
#include <cctype>
#include <cstdlib>

namespace toy {

void Lexer::getLineCol(llvm::StringRef buffer, const char *location, int &line, int &col) {
  line = 1;
  col = 1;
  const char *ptr = buffer.begin();
  // Ensure location is within buffer range [begin, end]
  if (location < buffer.begin() || location > buffer.end()) {
    line = 0; col = 0; 
    return;
  }
  
  while (ptr < location) {
    if (*ptr == '\n') {
      line++;
      col = 1;
    } else {
      col++;
    }
    ptr++;
  }
}

char Lexer::peek() const {
  if (cursor_ >= source_.size()) return 0;
  return source_[cursor_];
}

char Lexer::advance() {
  char c = peek();
  if (c != 0) {
    cursor_++;
  }
  return c;
}

void Lexer::skipWhitespace() {
  while (true) {
    char c = peek();
    if (std::isspace(c)) {
      advance();
    } else if (c == '#') {
      // Comment until end of line
      while (peek() != 0 && peek() != '\n' && peek() != '\r') {
        advance();
      }
    } else {
      break;
    }
  }
}

Token Lexer::makeToken(TokenKind kind, llvm::StringRef text) {
    return {kind, text};
}

Token Lexer::scanIdentifier() {
    const char *startPtr = source_.data() + cursor_;
    while (std::isalnum(peek()) || peek() == '_') {
      advance();
    }
    
    // Construct StringRef directly from buffer range
    const char *endPtr = source_.data() + cursor_;
    llvm::StringRef text(startPtr, endPtr - startPtr);

    if (text == "def") return makeToken(TokenKind::def, text);
    if (text == "extern") return makeToken(TokenKind::extern_kw, text);
    if (text == "var") return makeToken(TokenKind::var_kw, text);
    if (text == "return") return makeToken(TokenKind::return_kw, text);
    
    return makeToken(TokenKind::identifier, text);
}

Token Lexer::scanNumber() {
    const char *startPtr = source_.data() + cursor_;
    // Scan number without parsing value or storing copy
    bool seenDot = false;
    bool seenExp = false;
    while (true) {
       char p = peek();
       if (std::isdigit(p)) {
          advance();
       } else if (p == '.') {
          if (seenDot || seenExp) break;
          seenDot = true;
          advance();
       } else if (p == 'e' || p == 'E') {
          if (seenExp) break;
          seenExp = true;
          advance();
          if (peek() == '+' || peek() == '-') {
             advance();
          }
       } else {
          break;
       }
    }
    const char *endPtr = source_.data() + cursor_;
    return makeToken(TokenKind::number, llvm::StringRef(startPtr, endPtr - startPtr));
}

Token Lexer::scanString() {
    const char *startPtr = source_.data() + cursor_;
    advance(); // eat "
    while (true) {
        char c = peek();
        if (c == '"') {
            advance(); // eat "
            break;
        }
        if (c == 0 || c == '\n') {
            break;
        }
        advance();
    }
    const char *endPtr = source_.data() + cursor_;
    return makeToken(TokenKind::string, llvm::StringRef(startPtr, endPtr - startPtr));
}

Token Lexer::scan() {
  skipWhitespace();
  
  if (cursor_ >= source_.size()) {
    return makeToken(TokenKind::eof, llvm::StringRef());
  }

  char c = peek();

  if (std::isalpha(c)) {
      return scanIdentifier();
  }

  if (std::isdigit(c) || c == '.') {
      return scanNumber();
  }
  
  if (c == '"') {
      return scanString();
  }

  const char *startPtr = source_.data() + cursor_;
  advance(); 
  const char *endPtr = source_.data() + cursor_;
  llvm::StringRef text(startPtr, endPtr - startPtr);

  switch (c) {
    case ';': return makeToken(TokenKind::semicolon, text);
    case '=': return makeToken(TokenKind::equal, text);
    case '(': return makeToken(TokenKind::l_paren, text);
    case ')': return makeToken(TokenKind::r_paren, text);
    case '{': return makeToken(TokenKind::l_brace, text);
    case '}': return makeToken(TokenKind::r_brace, text);
    case '[': return makeToken(TokenKind::l_square, text);
    case ']': return makeToken(TokenKind::r_square, text);
    case ',': return makeToken(TokenKind::comma, text);
    default: 
      return makeToken(TokenKind::unknown, text);
  }
}

} // namespace toy
