#include "toyc/TokenStream.h"

namespace toy {
// TokenStream implementation
void TokenStream::ensureBuffer(int offset) {
    while (buffer_.size() <= static_cast<size_t>(offset)) {
        buffer_.push_back(lexer_.scan());
    }
}

const Token &TokenStream::peek(int offset) {
    ensureBuffer(offset);
    return buffer_[offset];
}

const Token &TokenStream::current() {
    return peek(0);
}

void TokenStream::advance() {
    if (!buffer_.empty())
        buffer_.pop_front();
    ensureBuffer(0);
}
}