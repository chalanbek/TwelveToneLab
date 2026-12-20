#include "PcCalculator/PCContext.h"
#include "PcCalculator/PCMatrixAction.h"
#include "PcCalculator/PCProject.h"

#include <gtest/gtest.h>

namespace {
AnalysisItem matrixItem(int id, int type, const PCVector &pcs){
    AnalysisItem item;
    item.type = AnalysisItem::Type::Matrix;
    item.refId = id;
    item.matrixType = type;
    item.pcs = pcs;
    return item;
}

TEST(MatrixBlockTest, createUndoRedo){
    PCContext ctx;
    AddMatrixToCanvasAction first(0);
    EXPECT_FALSE(first.execute(ctx));

    ctx.processUserSetInput("0 3 7");
    EXPECT_FALSE(first.execute(ctx));

    ctx.setMatrixType(PCCalc::PCMI);
    ASSERT_TRUE(first.execute(ctx));
    ASSERT_EQ(ctx.getAnalysis().canvas.size(), 1u);
    const AnalysisItem item = ctx.getAnalysis().canvas[0];
    EXPECT_EQ(item.refId, 1);
    EXPECT_EQ(item.matrixType, static_cast<int>(PCCalc::PCMI));
    EXPECT_EQ(item.pcs, (PCVector{0, 3, 7}));

    first.cancel(ctx);
    EXPECT_TRUE(ctx.getAnalysis().canvas.empty());
    ASSERT_TRUE(first.execute(ctx));
    ASSERT_EQ(ctx.getAnalysis().canvas.size(), 1u);
    EXPECT_EQ(ctx.getAnalysis().canvas[0], item);

    ctx.processUserSetInput("0 1 2 6");
    AddMatrixToCanvasAction second(0);
    ASSERT_TRUE(second.execute(ctx));
    ASSERT_EQ(ctx.getAnalysis().canvas.size(), 2u);
    EXPECT_EQ(ctx.getAnalysis().canvas[0].refId, 2);
    EXPECT_EQ(ctx.getAnalysis().canvas[1].refId, 1);
}

TEST(MatrixBlockTest, projectRoundTrip){
    PCSnapshot source;
    source.analysis.canvas = {matrixItem(3, PCCalc::PCMTyInv, {0, 4, 7}), matrixItem(1, PCCalc::PCMT, {2, 3, 5, 9})};

    const auto parsed = PCProject::parse(PCProject::serialize(source));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->analysis.canvas, source.analysis.canvas);
}

TEST(MatrixBlockTest, invalidMatrixItemIsRejected){
    PCProject::Error error = PCProject::Error::None;

    PCSnapshot badType;
    badType.analysis.canvas = {matrixItem(1, 9, {0, 4, 7})};
    EXPECT_FALSE(PCProject::parse(PCProject::serialize(badType), &error));
    EXPECT_EQ(error, PCProject::Error::Corrupted);

    PCSnapshot badSet;
    badSet.analysis.canvas = {matrixItem(1, 0, {0, 4})};
    EXPECT_FALSE(PCProject::parse(PCProject::serialize(badSet), &error));
    EXPECT_EQ(error, PCProject::Error::Corrupted);

    PCSnapshot duplicated;
    duplicated.analysis.canvas = {matrixItem(1, 0, {0, 4, 4})};
    EXPECT_FALSE(PCProject::parse(PCProject::serialize(duplicated), &error));
    EXPECT_EQ(error, PCProject::Error::Corrupted);
}

TEST(MatrixBlockTest, previousFormatVersionIsStillReadable){
    PCBytes data = PCProject::serialize(PCSnapshot());
    data[4] = 1;
    const auto parsed = PCProject::parse(data);
    ASSERT_TRUE(parsed);
    EXPECT_TRUE(parsed->analysis.canvas.empty());
}
}
