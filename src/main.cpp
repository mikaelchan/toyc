#include "Parser.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/raw_ostream.h"

namespace cl = llvm::cl;

static cl::opt<std::string> inputFilename(cl::Positional,
                                          cl::desc("<input toy file>"),
                                          cl::init("-"),
                                          cl::value_desc("filename"));

static cl::opt<bool> emitAST(
    "emit-ast", cl::desc("Output the AST dump"),
    cl::init(false)); // Just for show, currently always dumps if successful

int main(int argc, char **argv) {
  llvm::InitLLVM y(argc, argv);
  cl::ParseCommandLineOptions(argc, argv, "toyc compiler\n");

  auto fileOrErr = llvm::MemoryBuffer::getFileOrSTDIN(inputFilename);
  if (std::error_code ec = fileOrErr.getError()) {
    llvm::errs() << "Could not open input file: " << ec.message() << "\n";
    return -1;
  }

  std::string buffer = fileOrErr.get()->getBuffer().str();

  toy::Lexer lexer(inputFilename);
  lexer.init(std::move(buffer));

  toy::Parser parser(lexer);
  auto moduleAST = parser.parseModule();

  if (moduleAST) {
    if (emitAST) {
      moduleAST->dump();
    } else {
      // Default behavior for now? Maybe just dump.
      moduleAST->dump();
    }
  } else {
    llvm::errs() << "Error parsing module\n";
    return 1;
  }

  return 0;
}
