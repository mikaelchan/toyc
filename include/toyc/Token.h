#pragma once

#include "llvm/ADT/StringRef.h"
namespace toy {
  // Token kinds for the Toy language
enum class TokenKind {
  eof,
  def,
  extern_kw,
  var_kw,    
  return_kw, 
  identifier,
  number,
  semicolon, 
  equal,     
  l_paren,   
  r_paren,   
  l_brace,   
  r_brace,   
  l_square,  
  r_square,  
  comma,     
  string,    
  unknown
};

struct Token {
  TokenKind kind;
  llvm::StringRef text; // Zero-copy view into source buffer
};
}