#include "toyc/Lexer.h"
#include "toyc/Token.h"
#include <deque>

namespace toy {

class TokenStream {
public:
  TokenStream(Lexer &lexer) : lexer_(lexer) {
    buffer_.push_back(lexer_.scan());
    buffer_.push_back(lexer_.scan());
  }
  const Token &peek(int offset = 0);
  const Token &current();
  void advance();

  llvm::StringRef getBuffer() const { return lexer_.getBuffer(); }

private:
  std::deque<Token> buffer_;
  Lexer &lexer_;

  void ensureBuffer(int offset);
};
}