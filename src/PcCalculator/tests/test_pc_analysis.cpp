#include "PcCalculator/PCContext.h"
#include "PcCalculator/PCAction.h"

#include <gtest/gtest.h>

namespace {
AnalysisItem makeItem(AnalysisItem::Type type, int id){
    AnalysisItem item;
    item.type = type;
    item.refId = id;
    return item;
}

TEST(AnalysisTest, textBlockLifecycle){
    PCContext ctx;
    AddTextBlockAction add("a");
    ASSERT_TRUE(add.execute(ctx));
    ASSERT_EQ(ctx.getAnalysis().texts.size(), 1u);
    const int id = ctx.getAnalysis().texts[0].id;
    EXPECT_EQ(ctx.findTextBlock(id)->text, "a");

    EditTextBlockAction edit(id, "b");
    EXPECT_TRUE(edit.execute(ctx));
    EXPECT_EQ(ctx.findTextBlock(id)->text, "b");
    edit.cancel(ctx);
    EXPECT_EQ(ctx.findTextBlock(id)->text, "a");

    EditTextBlockAction same(id, "a");
    EXPECT_FALSE(same.execute(ctx));

    add.cancel(ctx);
    EXPECT_TRUE(ctx.getAnalysis().texts.empty());
    ASSERT_TRUE(add.execute(ctx));
    EXPECT_EQ(ctx.getAnalysis().texts[0].id, id);
}

TEST(AnalysisTest, resultIdSurvivesRedo){
    PCContext ctx;
    ctx.processUserSetInput("0 3 7");
    RecordResultAction record;
    ASSERT_TRUE(record.execute(ctx));
    const int id = ctx.getResults()[0].getId();
    record.cancel(ctx);
    EXPECT_TRUE(ctx.getResults().empty());
    ASSERT_TRUE(record.execute(ctx));
    ASSERT_EQ(ctx.getResults().size(), 1u);
    EXPECT_EQ(ctx.getResults()[0].getId(), id);
}

TEST(AnalysisTest, placeMoveRemove){
    PCContext ctx;
    ctx.processUserSetInput("0 3 7");
    RecordResultAction record;
    ASSERT_TRUE(record.execute(ctx));
    const int resultId = ctx.getResults()[0].getId();
    AddTextBlockAction add("t");
    ASSERT_TRUE(add.execute(ctx));
    const int textId = ctx.getAnalysis().texts[0].id;

    PlaceAnalysisItemAction placeResult(makeItem(AnalysisItem::Type::Result, resultId), 5);
    ASSERT_TRUE(placeResult.execute(ctx));
    PlaceAnalysisItemAction placeText(makeItem(AnalysisItem::Type::Text, textId), 0);
    ASSERT_TRUE(placeText.execute(ctx));
    PlaceAnalysisItemAction missing(makeItem(AnalysisItem::Type::Text, 999), 0);
    EXPECT_FALSE(missing.execute(ctx));

    ASSERT_EQ(ctx.getAnalysis().canvas.size(), 2u);
    EXPECT_EQ(ctx.getAnalysis().canvas[0], makeItem(AnalysisItem::Type::Text, textId));
    EXPECT_EQ(ctx.getAnalysis().canvas[1], makeItem(AnalysisItem::Type::Result, resultId));

    MoveAnalysisItemAction move(0, 1);
    ASSERT_TRUE(move.execute(ctx));
    EXPECT_EQ(ctx.getAnalysis().canvas[0], makeItem(AnalysisItem::Type::Result, resultId));
    move.cancel(ctx);
    EXPECT_EQ(ctx.getAnalysis().canvas[0], makeItem(AnalysisItem::Type::Text, textId));

    RemoveAnalysisItemAction remove(0);
    ASSERT_TRUE(remove.execute(ctx));
    EXPECT_EQ(ctx.getAnalysis().canvas.size(), 1u);
    remove.cancel(ctx);
    EXPECT_EQ(ctx.getAnalysis().canvas[0], makeItem(AnalysisItem::Type::Text, textId));
}

TEST(AnalysisTest, addTextToCanvasIsOneStep){
    PCContext ctx;
    AddTextBlockAction first("x");
    ASSERT_TRUE(first.execute(ctx));
    PlaceAnalysisItemAction place(makeItem(AnalysisItem::Type::Text, ctx.getAnalysis().texts[0].id), 0);
    ASSERT_TRUE(place.execute(ctx));

    AddTextToCanvasAction add("", 0);
    ASSERT_TRUE(add.execute(ctx));
    ASSERT_EQ(ctx.getAnalysis().texts.size(), 2u);
    ASSERT_EQ(ctx.getAnalysis().canvas.size(), 2u);
    const int id = ctx.getAnalysis().texts[1].id;
    EXPECT_EQ(ctx.getAnalysis().canvas[0], makeItem(AnalysisItem::Type::Text, id));

    add.cancel(ctx);
    EXPECT_EQ(ctx.getAnalysis().texts.size(), 1u);
    EXPECT_EQ(ctx.getAnalysis().canvas.size(), 1u);
    ASSERT_TRUE(add.execute(ctx));
    EXPECT_EQ(ctx.getAnalysis().canvas[0], makeItem(AnalysisItem::Type::Text, id));
}

TEST(AnalysisTest, deleteTextBlockRestoresPlacements){
    PCContext ctx;
    AddTextBlockAction add("t");
    ASSERT_TRUE(add.execute(ctx));
    const int textId = ctx.getAnalysis().texts[0].id;
    PlaceAnalysisItemAction first(makeItem(AnalysisItem::Type::Text, textId), 0);
    PlaceAnalysisItemAction second(makeItem(AnalysisItem::Type::Text, textId), 1);
    ASSERT_TRUE(first.execute(ctx));
    ASSERT_TRUE(second.execute(ctx));

    DeleteTextBlockAction del(textId);
    ASSERT_TRUE(del.execute(ctx));
    EXPECT_TRUE(ctx.getAnalysis().texts.empty());
    EXPECT_TRUE(ctx.getAnalysis().canvas.empty());

    del.cancel(ctx);
    EXPECT_EQ(ctx.getAnalysis().texts.size(), 1u);
    EXPECT_EQ(ctx.getAnalysis().canvas.size(), 2u);
}
}
