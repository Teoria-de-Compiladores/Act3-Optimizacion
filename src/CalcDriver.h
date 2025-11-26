#pragma once
#include <any>
#include <map>
#include <memory>
#include <string>
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/StandardInstrumentations.h"
#include "llvm/Transforms/InstCombine/InstCombine.h"
#include "llvm/Transforms/Scalar.h"
#include "llvm/Transforms/Scalar/GVN.h"
#include "llvm/Transforms/Scalar/Reassociate.h"
#include "llvm/Transforms/Scalar/SimplifyCFG.h"

#include "CalcBaseVisitor.h"

using namespace antlr4;
using namespace llvm;

class CalcDriver : public CalcBaseVisitor {
private:
  enum ExprType { CONSTANT, VALUE };
  struct ExprValue {
    ExprType type;
    std::any value;
  };

  // std::map<std::string, float> symbols;
  std::map<std::string, Value *> locals;

  LLVMContext context;
  std::unique_ptr<Module> module;
  std::unique_ptr<IRBuilder<>> irBuilder;
  Value *formatStr;
  FunctionCallee printfFunc;

  bool optimize;  // flag

  Value *getValue(std::any thingy) {
    auto exprValue = std::any_cast<ExprValue>(thingy);
    if (exprValue.type == CONSTANT) {
      return std::any_cast<Constant *>(exprValue.value);
    } else {
      return std::any_cast<Value *>(exprValue.value);
    }
  }

public:
  explicit CalcDriver(bool optimize_)
      : module(std::make_unique<Module>("Calc", context)),
        irBuilder(std::make_unique<IRBuilder<>>(context)),
        formatStr(nullptr),
        optimize(optimize_) {}

  // program : statement* ;
  std::any visitProgram(CalcParser::ProgramContext *ctx) override {
    // define i32 @main()
    Function *mainFunc =
        Function::Create(FunctionType::get(Type::getInt32Ty(context), false),
                         Function::ExternalLinkage, "main", *module);

    // begin:
    irBuilder->SetInsertPoint(BasicBlock::Create(context, "begin", mainFunc));

    // printf config
    formatStr =
        irBuilder->CreateGlobalString("Result: %f\n", "str_printf_fmt");
    auto *printfType = FunctionType::get(
        Type::getInt32Ty(context),
        {PointerType::getUnqual(context)},
        true);
    printfFunc = module->getOrInsertFunction("printf", printfType);

    // generar IR de todas las statements
    visitChildren(ctx);

    // end:
    auto endBB = BasicBlock::Create(context, "end", mainFunc);
    irBuilder->CreateBr(endBB);
    irBuilder->SetInsertPoint(endBB);
    irBuilder->CreateRet(ConstantInt::get(Type::getInt32Ty(context), 0));
    
    //OPTIMIZACION
    if (optimize) {
      auto TheFPM = std::make_unique<FunctionPassManager>();
      auto TheLAM = std::make_unique<LoopAnalysisManager>();
      auto TheFAM = std::make_unique<FunctionAnalysisManager>();
      auto TheCGAM = std::make_unique<CGSCCAnalysisManager>();
      auto TheMAM = std::make_unique<ModuleAnalysisManager>();
      auto ThePIC = std::make_unique<PassInstrumentationCallbacks>();
      auto TheSI  = std::make_unique<StandardInstrumentations>(context, true);

      TheSI->registerCallbacks(*ThePIC, TheMAM.get());

      TheFPM->addPass(InstCombinePass());
      TheFPM->addPass(ReassociatePass());
      TheFPM->addPass(GVNPass());
      TheFPM->addPass(SimplifyCFGPass());

      PassBuilder PB;
      PB.registerModuleAnalyses(*TheMAM);
      PB.registerFunctionAnalyses(*TheFAM);
      PB.registerLoopAnalyses(*TheLAM);
      PB.registerCGSCCAnalyses(*TheCGAM);
      PB.crossRegisterProxies(*TheLAM, *TheFAM, *TheCGAM, *TheMAM);

      for (Function &F : module->functions()) {
        if (!F.isDeclaration())
          TheFPM->run(F, *TheFAM);
      }
    }

    // para imprimir el IR resultante (optimizado o no)
    outs() << *module << "\n";

    return std::any();
  }

  // statement: expr #statExpr
  std::any visitStatExpr(CalcParser::StatExprContext *ctx) override {
    auto val = getValue(visit(ctx->expr()));

    std::vector<Value *> printArgs;
    printArgs.push_back(formatStr);
    printArgs.push_back(val);

    irBuilder->CreateCall(printfFunc, printArgs);
    return std::any();
  }

  // statement: ID '=' expr #statAssign
  std::any visitStatAssign(CalcParser::StatAssignContext *ctx) override {
      // valor de la expresión del lado derecho
      Value *val = getValue(visit(ctx->expr()));
      std::string name = ctx->ID()->getText();

      // ¿ya existe la variable?
      Value *ptr = nullptr;
      auto it = locals.find(name);
      if (it == locals.end()) {
          // primera vez: reservamos espacio (alloca)
          ptr = irBuilder->CreateAlloca(Type::getDoubleTy(context), nullptr, name);
          locals[name] = ptr;
      } else {
          ptr = it->second;
      }

      // se guarda val en la variable
      irBuilder->CreateStore(val, ptr);

      return std::any();
  }


  std::any visitExprPar(CalcParser::ExprParContext *ctx) override {
    return visit(ctx->expr());
  }

  std::any visitExprAddSub(CalcParser::ExprAddSubContext *ctx) override {
    auto lhs = getValue(visit(ctx->expr(0)));
    auto rhs = getValue(visit(ctx->expr(1)));
    Value *res = nullptr;

    if (ctx->op->getType() == CalcParser::ADD)
      res = irBuilder->CreateFAdd(lhs, rhs, "addres");
    else
      res = irBuilder->CreateFSub(lhs, rhs, "subres");

    return std::any(ExprValue{VALUE, res});
  }

  // expr: ID #exprId
  std::any visitExprId(CalcParser::ExprIdContext *ctx) override {
      std::string name = ctx->ID()->getText();
      auto it = locals.find(name);

      if (it == locals.end()) {
          // variable no definida: se tratamos como 0.0
          auto zero = ConstantFP::get(Type::getDoubleTy(context), 0.0);
          return std::any(ExprValue{CONSTANT, zero});
      }

      // se carga el valor almacenado en la variable
      Value *loaded =
          irBuilder->CreateLoad(Type::getDoubleTy(context), it->second, name + "_val");

      return std::any(ExprValue{VALUE, loaded});
  }


  std::any visitExprNum(CalcParser::ExprNumContext *ctx) override {
    auto val = (ctx->SUB() ? -1 : 1) * std::stof(ctx->NUM()->getText());
    auto literal = ConstantFP::get(Type::getDoubleTy(context), val);
    return std::any(ExprValue{CONSTANT, literal});
  }

  std::any visitExprMulDiv(CalcParser::ExprMulDivContext *ctx) override {
    auto lhs = getValue(visit(ctx->expr(0)));
    auto rhs = getValue(visit(ctx->expr(1)));
    Value *res = nullptr;

    if (ctx->op->getType() == CalcParser::MUL)
      res = irBuilder->CreateFMul(lhs, rhs, "mulres");
    else
      res = irBuilder->CreateFDiv(lhs, rhs, "divres");

    return std::any(ExprValue{VALUE, res});
  }
};
