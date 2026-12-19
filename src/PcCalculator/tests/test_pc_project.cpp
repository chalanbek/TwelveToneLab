#include "PcCalculator/PCProject.h"
#include "PcCalculator/PCContext.h"
#include "PcCalculator/PCAction.h"

#include <gtest/gtest.h>

namespace {
PCBytesPtr bytesOf(std::initializer_list<int> values){
    PCBytes result;
    for(int v : values) result.push_back(static_cast<std::uint8_t>(v));
    return std::make_shared<const PCBytes>(std::move(result));
}

PCSnapshot fullSnapshot(){
    PCSnapshot s;
    s.set = {0, 4, 7};
    s.userSetInput = "0 4 7";
    s.userForteNumberInput = "3-11";
    s.matrixType = PCCalc::PCMTyInv;
    s.subsetsType = PCCalc::PCstTRICHORD;
    s.supsetsType = PCCalc::PCstNONACHORD;
    s.results = {{3, {0, 3, 7}, "minor"}, {5, {0, 1, 2, 6}, "описание"}};
    s.nextResultId = 9;

    s.pdf.path = "/home/user/docs/score.pdf";
    s.pdf.data = bytesOf({0x25, 0x50, 0x44, 0x46, 0, 255});
    PdfMark rect;
    rect.page = 1;
    rect.x = 1.5;
    rect.y = 2.5;
    rect.width = 30.25;
    rect.height = 40.75;
    rect.color = 0xff1e63ffu;
    rect.size = 3;
    PdfMark text;
    text.type = PdfMark::Type::Text;
    text.text = "<0, 0, 1, 1, 1, 0>";
    text.size = 14;
    s.pdf.marks = {rect, text};
    s.pdfStyle.color = 0xffe53935u;
    s.pdfStyle.lineWidth = 5;
    s.pdfStyle.fontSize = 20;

    s.midi.path = "C:\\music\\song.mid";
    s.midi.data = bytesOf({'M', 'T', 'h', 'd', 1, 2, 3});
    s.midi.tracks = {0, 2};
    s.midi.from = 1.25;
    s.midi.to = 7.5;
    s.midi.configured = true;

    s.analysis.texts = {{2, "# Заголовок"}, {4, "text"}};
    s.analysis.nextTextId = 7;
    AnalysisItem a;
    a.type = AnalysisItem::Type::Text;
    a.refId = 4;
    AnalysisItem b;
    b.type = AnalysisItem::Type::Result;
    b.refId = 3;
    s.analysis.canvas = {a, b, a};
    return s;
}

TEST(PCProjectTest, emptyRoundTrip){
    PCProject::Error error = PCProject::Error::Corrupted;
    const auto parsed = PCProject::parse(PCProject::serialize(PCSnapshot()), &error);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(error, PCProject::Error::None);
    EXPECT_TRUE(parsed->set.empty());
    EXPECT_TRUE(parsed->results.empty());
    EXPECT_FALSE(parsed->pdf.data);
    EXPECT_FALSE(parsed->midi.data);
    EXPECT_EQ(parsed->matrixType, PCCalc::PCMUndefined);
    EXPECT_EQ(parsed->nextResultId, 1);
}

TEST(PCProjectTest, fullRoundTrip){
    const PCSnapshot source = fullSnapshot();
    const auto parsed = PCProject::parse(PCProject::serialize(source));
    ASSERT_TRUE(parsed);

    EXPECT_EQ(parsed->set, source.set);
    EXPECT_EQ(parsed->userSetInput, source.userSetInput);
    EXPECT_EQ(parsed->userForteNumberInput, source.userForteNumberInput);
    EXPECT_EQ(parsed->matrixType, source.matrixType);
    EXPECT_EQ(parsed->subsetsType, source.subsetsType);
    EXPECT_EQ(parsed->supsetsType, source.supsetsType);
    EXPECT_EQ(parsed->nextResultId, 9);

    ASSERT_EQ(parsed->results.size(), 2u);
    EXPECT_EQ(parsed->results[1].id, 5);
    EXPECT_EQ(parsed->results[1].pcs, (PCVector{0, 1, 2, 6}));
    EXPECT_EQ(parsed->results[1].description, "описание");

    ASSERT_TRUE(parsed->pdf.data);
    EXPECT_EQ(*parsed->pdf.data, *source.pdf.data);
    EXPECT_EQ(parsed->pdf.path, "score.pdf");
    ASSERT_EQ(parsed->pdf.marks.size(), 2u);
    EXPECT_EQ(parsed->pdf.marks[0].page, 1);
    EXPECT_DOUBLE_EQ(parsed->pdf.marks[0].width, 30.25);
    EXPECT_EQ(parsed->pdf.marks[0].color, 0xff1e63ffu);
    EXPECT_EQ(parsed->pdf.marks[1].type, PdfMark::Type::Text);
    EXPECT_EQ(parsed->pdf.marks[1].text, "<0, 0, 1, 1, 1, 0>");
    EXPECT_EQ(parsed->pdfStyle, source.pdfStyle);

    ASSERT_TRUE(parsed->midi.data);
    EXPECT_EQ(*parsed->midi.data, *source.midi.data);
    EXPECT_EQ(parsed->midi.path, "song.mid");
    EXPECT_EQ(parsed->midi.tracks, source.midi.tracks);
    EXPECT_DOUBLE_EQ(parsed->midi.from, 1.25);
    EXPECT_DOUBLE_EQ(parsed->midi.to, 7.5);
    EXPECT_TRUE(parsed->midi.configured);

    ASSERT_EQ(parsed->analysis.texts.size(), 2u);
    EXPECT_EQ(parsed->analysis.texts[0].text, "# Заголовок");
    EXPECT_EQ(parsed->analysis.nextTextId, 7);
    ASSERT_EQ(parsed->analysis.canvas.size(), 3u);
    EXPECT_EQ(parsed->analysis.canvas[1], source.analysis.canvas[1]);
}

TEST(PCProjectTest, marksWithoutPdfAreNotStored){
    PCSnapshot s;
    s.pdf.marks.resize(2);
    const auto parsed = PCProject::parse(PCProject::serialize(s));
    ASSERT_TRUE(parsed);
    EXPECT_TRUE(parsed->pdf.marks.empty());
}

TEST(PCProjectTest, errors){
    PCProject::Error error = PCProject::Error::None;
    const PCBytes good = PCProject::serialize(fullSnapshot());

    EXPECT_FALSE(PCProject::parse(PCBytes(), &error));
    EXPECT_EQ(error, PCProject::Error::NotProject);

    PCBytes notProject = good;
    notProject[0] = 'X';
    EXPECT_FALSE(PCProject::parse(notProject, &error));
    EXPECT_EQ(error, PCProject::Error::NotProject);

    PCBytes version = good;
    version[4] = 99;
    EXPECT_FALSE(PCProject::parse(version, &error));
    EXPECT_EQ(error, PCProject::Error::UnsupportedVersion);

    PCBytes flipped = good;
    flipped[good.size() / 2] ^= 0x40;
    EXPECT_FALSE(PCProject::parse(flipped, &error));
    EXPECT_EQ(error, PCProject::Error::Corrupted);

    PCBytes cut = good;
    cut.resize(good.size() - 7);
    EXPECT_FALSE(PCProject::parse(cut, &error));
    EXPECT_EQ(error, PCProject::Error::Corrupted);

    PCBytes magicOnly(good.begin(), good.begin() + 4);
    EXPECT_FALSE(PCProject::parse(magicOnly, &error));
    EXPECT_EQ(error, PCProject::Error::Corrupted);

    PCBytes extended = good;
    extended.push_back(0);
    EXPECT_FALSE(PCProject::parse(extended, &error));
    EXPECT_EQ(error, PCProject::Error::Corrupted);
}

TEST(PCProjectTest, contextRoundTrip){
    PCContext source;
    source.processUserSetInput("0 3 7");
    source.setMatrixType(PCCalc::PCMIyInv);
    source.setSubSetsType(PCCalc::PCstTRICHORD);
    source.setSupSetsType(PCCalc::PCstTETRACHORD);
    ASSERT_TRUE(RecordResultAction().execute(source));
    EditDescriptionAction(0, "first").execute(source);
    source.processUserSetInput("0 1 2 6");
    ASSERT_TRUE(RecordResultAction().execute(source));
    EditDescriptionAction(1, "second").execute(source);
    source.processUserSetInput("11 4 8 1 6");
    source.addTextBlock("note");
    source.insertAnalysisItem(0, [&]{
        AnalysisItem item;
        item.type = AnalysisItem::Type::Result;
        item.refId = source.getResults()[1].getId();
        return item;
    }());
    ReplacePdfAction("/tmp/a.pdf", bytesOf({1, 2, 3})).execute(source);
    ReplaceMidiAction("/tmp/a.mid", bytesOf({4, 5})).execute(source);

    const auto parsed = PCProject::parse(PCProject::serialize(source.snapshot()));
    ASSERT_TRUE(parsed);
    PCContext restored;
    restored.restore(*parsed);

    EXPECT_EQ(restored.getUserSetInput(), source.getUserSetInput());
    EXPECT_EQ(restored.getUserForteNuberInput(), source.getUserForteNuberInput());
    EXPECT_EQ(restored.getNormalForm(), source.getNormalForm());
    EXPECT_EQ(restored.getIcVector(), source.getIcVector());
    EXPECT_EQ(restored.getMatrixType(), PCCalc::PCMIyInv);
    EXPECT_EQ(restored.getMatrix().getMatrixData(), source.getMatrix().getMatrixData());
    EXPECT_EQ(restored.getSubSetsText(), source.getSubSetsText());
    EXPECT_EQ(restored.getSupSetsText(), source.getSupSetsText());

    ASSERT_EQ(restored.getResults().size(), 2u);
    for(size_t i = 0; i < 2; ++i){
        const PCResult &a = source.getResults()[i];
        const PCResult &b = restored.getResults()[i];
        EXPECT_EQ(a.getId(), b.getId());
        EXPECT_EQ(a.getForteNumber(), b.getForteNumber());
        EXPECT_EQ(a.getNormalForm(), b.getNormalForm());
        EXPECT_EQ(a.getPrimeForm(), b.getPrimeForm());
        EXPECT_EQ(a.getVector(), b.getVector());
        EXPECT_EQ(a.getDesription(), b.getDesription());
    }

    ASSERT_EQ(restored.getAnalysis().texts.size(), 1u);
    EXPECT_EQ(restored.findTextBlock(restored.getAnalysis().texts[0].id)->text, "note");
    EXPECT_EQ(restored.getAnalysis().canvas.size(), 1u);
    ASSERT_TRUE(restored.getPdf().data);
    EXPECT_EQ(*restored.getPdf().data, (PCBytes{1, 2, 3}));
    EXPECT_EQ(restored.getPdf().path, "a.pdf");
    ASSERT_TRUE(restored.getMidi().data);
    EXPECT_EQ(*restored.getMidi().data, (PCBytes{4, 5}));

    ASSERT_TRUE(RecordResultAction().execute(restored));
    EXPECT_GT(restored.getResults().back().getId(), restored.getResults()[1].getId());
}

TEST(PCProjectTest, replaceActionsKeepEmbeddedData){
    PCContext ctx;
    EXPECT_FALSE(ReplacePdfAction("").execute(ctx));
    ReplacePdfAction first("a.pdf", bytesOf({1}));
    ASSERT_TRUE(first.execute(ctx));
    EXPECT_FALSE(ReplacePdfAction("a.pdf", bytesOf({1})).execute(ctx));
    ReplacePdfAction second("a.pdf", bytesOf({2}));
    ASSERT_TRUE(second.execute(ctx));
    second.cancel(ctx);
    EXPECT_EQ(*ctx.getPdf().data, PCBytes{1});
    first.cancel(ctx);
    EXPECT_FALSE(ctx.getPdf().data);
}
}
