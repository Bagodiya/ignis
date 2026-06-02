#include "ignis/IgnisOps.h"
#include "ignis/Passes.h"

#include "mlir/Dialect/Arith/IR/Arith.h"
#include "mlir/Dialect/ControlFlow/IR/ControlFlow.h"
#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Dialect/MemRef/IR/MemRef.h"
#include "mlir/Dialect/SCF/IR/SCF.h"
#include "mlir/IR/Builders.h"
#include "mlir/Transforms/DialectConversion.h"

namespace mlir {
namespace ignis {
#define GEN_PASS_DEF_LOWERIGNIS
#include "ignis/Passes.h.inc"
} // namespace ignis
} // namespace mlir

using namespace mlir;
using namespace mlir::ignis;

namespace {

//===----------------------------------------------------------------------===//
// Scalar arithmetic
//===----------------------------------------------------------------------===//

struct ConstantOpLowering : OpConversionPattern<ConstantOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(ConstantOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    rewriter.replaceOpWithNewOp<arith::ConstantOp>(op, op.getValue());
    return success();
  }
};

struct BinaryOpLowering : OpConversionPattern<BinaryOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(BinaryOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    Location loc = op.getLoc();
    Value l = adaptor.getLhs(), r = adaptor.getRhs();
    bool isFloat = isa<FloatType>(op.getType());
    Value res;
    switch (op.getKind()) {
    case BinaryKind::Add:
      res = isFloat ? Value(rewriter.create<arith::AddFOp>(loc, l, r))
                    : Value(rewriter.create<arith::AddIOp>(loc, l, r));
      break;
    case BinaryKind::Sub:
      res = isFloat ? Value(rewriter.create<arith::SubFOp>(loc, l, r))
                    : Value(rewriter.create<arith::SubIOp>(loc, l, r));
      break;
    case BinaryKind::Mul:
      res = isFloat ? Value(rewriter.create<arith::MulFOp>(loc, l, r))
                    : Value(rewriter.create<arith::MulIOp>(loc, l, r));
      break;
    case BinaryKind::Div:
      res = isFloat ? Value(rewriter.create<arith::DivFOp>(loc, l, r))
                    : Value(rewriter.create<arith::DivSIOp>(loc, l, r));
      break;
    case BinaryKind::Mod:
      res = rewriter.create<arith::RemSIOp>(loc, l, r);
      break;
    }
    rewriter.replaceOp(op, res);
    return success();
  }
};

struct CmpOpLowering : OpConversionPattern<CmpOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(CmpOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    Location loc = op.getLoc();
    Value l = adaptor.getLhs(), r = adaptor.getRhs();
    bool isFloat = isa<FloatType>(op.getLhs().getType());
    if (isFloat) {
      arith::CmpFPredicate pred;
      switch (op.getPredicate()) {
      case CmpKind::Lt: pred = arith::CmpFPredicate::OLT; break;
      case CmpKind::Le: pred = arith::CmpFPredicate::OLE; break;
      case CmpKind::Gt: pred = arith::CmpFPredicate::OGT; break;
      case CmpKind::Ge: pred = arith::CmpFPredicate::OGE; break;
      case CmpKind::Eq: pred = arith::CmpFPredicate::OEQ; break;
      case CmpKind::Ne: pred = arith::CmpFPredicate::ONE; break;
      }
      rewriter.replaceOpWithNewOp<arith::CmpFOp>(op, pred, l, r);
    } else {
      arith::CmpIPredicate pred;
      switch (op.getPredicate()) {
      case CmpKind::Lt: pred = arith::CmpIPredicate::slt; break;
      case CmpKind::Le: pred = arith::CmpIPredicate::sle; break;
      case CmpKind::Gt: pred = arith::CmpIPredicate::sgt; break;
      case CmpKind::Ge: pred = arith::CmpIPredicate::sge; break;
      case CmpKind::Eq: pred = arith::CmpIPredicate::eq; break;
      case CmpKind::Ne: pred = arith::CmpIPredicate::ne; break;
      }
      rewriter.replaceOpWithNewOp<arith::CmpIOp>(op, pred, l, r);
    }
    return success();
  }
};

struct NegOpLowering : OpConversionPattern<NegOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(NegOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    Location loc = op.getLoc();
    Value operand = adaptor.getOperand();
    if (isa<FloatType>(op.getType())) {
      rewriter.replaceOpWithNewOp<arith::NegFOp>(op, operand);
    } else {
      Value zero = rewriter.create<arith::ConstantOp>(
          loc, rewriter.getIntegerAttr(op.getType(), 0));
      rewriter.replaceOpWithNewOp<arith::SubIOp>(op, zero, operand);
    }
    return success();
  }
};

struct NotOpLowering : OpConversionPattern<NotOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(NotOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    Location loc = op.getLoc();
    Value one = rewriter.create<arith::ConstantOp>(
        loc, rewriter.getIntegerAttr(rewriter.getI1Type(), 1));
    rewriter.replaceOpWithNewOp<arith::XOrIOp>(op, adaptor.getOperand(), one);
    return success();
  }
};

//===----------------------------------------------------------------------===//
// Calls, return, print
//===----------------------------------------------------------------------===//

struct CallOpLowering : OpConversionPattern<ignis::CallOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(ignis::CallOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    rewriter.replaceOpWithNewOp<func::CallOp>(
        op, op.getCallee(), op.getResultTypes(), adaptor.getArgs());
    return success();
  }
};

struct ReturnOpLowering : OpConversionPattern<ignis::ReturnOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(ignis::ReturnOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    rewriter.replaceOpWithNewOp<func::ReturnOp>(op, adaptor.getOperands());
    return success();
  }
};

struct PrintOpLowering : OpConversionPattern<PrintOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(PrintOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    Location loc = op.getLoc();
    Type t = op.getValue().getType();
    Value arg = adaptor.getValue();
    StringRef callee;
    if (t.isInteger(1)) {
      arg = rewriter.create<arith::ExtUIOp>(loc, rewriter.getI64Type(), arg);
      callee = "ignis_print_bool";
    } else if (isa<FloatType>(t)) {
      callee = "ignis_print_float";
    } else {
      callee = "ignis_print_int";
    }
    rewriter.create<func::CallOp>(loc, callee, TypeRange{}, ValueRange{arg});
    rewriter.eraseOp(op);
    return success();
  }
};

//===----------------------------------------------------------------------===//
// Structured control flow
//===----------------------------------------------------------------------===//

struct IfOpLowering : OpConversionPattern<IfOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(IfOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    bool hasElse = !op.getElseRegion().empty();
    auto newIf = rewriter.create<scf::IfOp>(op.getLoc(), TypeRange{},
                                            adaptor.getCondition(), hasElse);

    rewriter.eraseBlock(&newIf.getThenRegion().front());
    rewriter.inlineRegionBefore(op.getThenRegion(), newIf.getThenRegion(),
                                newIf.getThenRegion().end());
    if (hasElse) {
      rewriter.eraseBlock(&newIf.getElseRegion().front());
      rewriter.inlineRegionBefore(op.getElseRegion(), newIf.getElseRegion(),
                                  newIf.getElseRegion().end());
    }
    rewriter.eraseOp(op);
    return success();
  }
};

struct WhileOpLowering : OpConversionPattern<WhileOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(WhileOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    auto newWhile = rewriter.create<scf::WhileOp>(op.getLoc(), TypeRange{},
                                                  ValueRange{});
    rewriter.inlineRegionBefore(op.getCondRegion(), newWhile.getBefore(),
                                newWhile.getBefore().end());
    rewriter.inlineRegionBefore(op.getBodyRegion(), newWhile.getAfter(),
                                newWhile.getAfter().end());
    rewriter.eraseOp(op);
    return success();
  }
};

struct YieldOpLowering : OpConversionPattern<YieldOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(YieldOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    rewriter.replaceOpWithNewOp<scf::YieldOp>(op, ValueRange{});
    return success();
  }
};

struct ConditionOpLowering : OpConversionPattern<ConditionOp> {
  using OpConversionPattern::OpConversionPattern;
  LogicalResult
  matchAndRewrite(ConditionOp op, OpAdaptor adaptor,
                  ConversionPatternRewriter &rewriter) const override {
    rewriter.replaceOpWithNewOp<scf::ConditionOp>(op, adaptor.getCondition(),
                                                  ValueRange{});
    return success();
  }
};

//===----------------------------------------------------------------------===//
// Pass
//===----------------------------------------------------------------------===//

void ensureRuntimeDecls(ModuleOp module) {
  OpBuilder builder(module.getBodyRegion());
  auto i64 = builder.getI64Type();
  auto f64 = builder.getF64Type();
  auto declare = [&](StringRef name, Type argType) {
    if (module.lookupSymbol<func::FuncOp>(name))
      return;
    auto fnType = builder.getFunctionType({argType}, {});
    auto fn = builder.create<func::FuncOp>(module.getLoc(), name, fnType);
    fn.setPrivate();
  };
  declare("ignis_print_int", i64);
  declare("ignis_print_float", f64);
  declare("ignis_print_bool", i64);
}

struct LowerIgnisPass : impl::LowerIgnisBase<LowerIgnisPass> {
  void runOnOperation() override {
    ModuleOp module = getOperation();
    ensureRuntimeDecls(module);

    ConversionTarget target(getContext());
    target.addLegalDialect<arith::ArithDialect, scf::SCFDialect,
                           cf::ControlFlowDialect, func::FuncDialect,
                           memref::MemRefDialect>();
    target.addIllegalDialect<IgnisDialect>();

    RewritePatternSet patterns(&getContext());
    patterns.add<ConstantOpLowering, BinaryOpLowering, CmpOpLowering,
                 NegOpLowering, NotOpLowering, CallOpLowering, ReturnOpLowering,
                 PrintOpLowering, IfOpLowering, WhileOpLowering, YieldOpLowering,
                 ConditionOpLowering>(&getContext());

    if (failed(applyPartialConversion(module, target, std::move(patterns))))
      signalPassFailure();
  }
};

} // namespace

std::unique_ptr<Pass> mlir::ignis::createLowerIgnisPass() {
  return std::make_unique<LowerIgnisPass>();
}
