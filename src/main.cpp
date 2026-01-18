#include "toyc/MLIRGen.h"
#include "toyc/Parser.h"
#include "toyc/ASTDumper.h"
#include "toyc/Dialect/ToyDialect.h"

#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/Verifier.h"

#include "llvm/Support/CommandLine.h"
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/ErrorOr.h"
#include "llvm/Support/raw_ostream.h"

using namespace toy;
namespace cl = llvm::cl;

static cl::opt<std::string> inputFilename(cl::Positional, cl::desc("<input toy file>"), cl::init("-"), cl::value_desc("filename"));

enum Action {
    DumpAST,
    DumpMLIR
};

static cl::opt<Action> emitAction("emit", cl::desc("Select the kind of output desired"),
    cl::values(
        clEnumValN(DumpAST, "ast", "output the AST dump"),
        clEnumValN(DumpMLIR, "mlir", "output the MLIR dump")
    )
);

int main(int argc, char **argv) {
    llvm::InitLLVM x(argc, argv);
    cl::ParseCommandLineOptions(argc, argv, "toyc - the toy compiler\n");

    // Register Toy Dialect
    mlir::MLIRContext context;
    context.getOrLoadDialect<toy::ToyDialect>();

    llvm::ErrorOr<std::unique_ptr<llvm::MemoryBuffer>> fileOrErr = llvm::MemoryBuffer::getFileOrSTDIN(inputFilename);
    if (std::error_code ec = fileOrErr.getError()) {
        llvm::errs() << "Could not open input file: " << ec.message() << "\n";
        return 1;
    }

    llvm::StringRef buffer = fileOrErr.get()->getBuffer();
    Lexer lexer(buffer);
    TokenStream stream(lexer);
    Parser parser(stream);

    std::unique_ptr<TranslationUnitAST> moduleAST = parser.parse();
    if (!moduleAST) {
        return 0; // Error already logged? Or just partial?
    }

    if (emitAction == Action::DumpAST) {
        ASTDumper dumper;
        for (auto &fn : moduleAST->getFunctions()) {
            llvm::outs() << "Parsed function definition.\n";
            fn->accept(dumper);
        }
        for (auto &proto : moduleAST->getPrototypes()) {
            llvm::outs() << "Parsed extern.\n";
            proto->accept(dumper);
        }
    } else if (emitAction == Action::DumpMLIR) {
        mlir::OwningOpRef<mlir::ModuleOp> module = mlirGen(context, *moduleAST);
        if (!module) return 1;
        module->print(llvm::outs());
    }

    return 0;
}
