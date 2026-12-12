#include "PcCalculator/ForteTable.h"
#include "PcCalculator/PCSetClass.h"
#include "PcCalculator/PCSet.h"

#include <gtest/gtest.h>
using PCCalc::PCValNum, PCCalc::pitchesByString, PCCalc::processFNumString;

namespace {
TEST(ForteTableTest, valPCName){
    EXPECT_TRUE(PCValNum("3-1"));
    EXPECT_TRUE(PCValNum("9-11"));
    EXPECT_TRUE(PCValNum("5-5"));
    EXPECT_TRUE(PCValNum("4-z29"));
    EXPECT_TRUE(PCValNum("4-Z15"));

    EXPECT_FALSE(PCValNum("1-1"));
    EXPECT_FALSE(PCValNum("10-1"));
    EXPECT_FALSE(PCValNum("5-17z"));
    EXPECT_FALSE(PCValNum("726"));
    EXPECT_FALSE(PCValNum("8.22"));

    EXPECT_TRUE(PCValNum("3-0"));
    EXPECT_TRUE(PCValNum("9-9"));
    EXPECT_TRUE(PCValNum("7-99"));
    EXPECT_TRUE(PCValNum("8-00"));
    EXPECT_TRUE(PCValNum("6-z1"));
    EXPECT_TRUE(PCValNum("6-Z0"));
    EXPECT_TRUE(PCValNum("5-z99"));

    EXPECT_FALSE(PCValNum(""));
    EXPECT_FALSE(PCValNum("5"));
    EXPECT_FALSE(PCValNum("5-"));
    EXPECT_FALSE(PCValNum("5-z"));
    EXPECT_FALSE(PCValNum("5-Z"));
    EXPECT_FALSE(PCValNum("-5-1"));
    EXPECT_FALSE(PCValNum("55-1"));
    EXPECT_FALSE(PCValNum("5--1"));
    EXPECT_FALSE(PCValNum("5-123"));
    EXPECT_FALSE(PCValNum("5-z123"));
    EXPECT_FALSE(PCValNum("5-zz1"));
    EXPECT_FALSE(PCValNum("5-1z"));
    EXPECT_FALSE(PCValNum("5-z-1"));
    EXPECT_FALSE(PCValNum("5-1-"));
    EXPECT_FALSE(PCValNum("5-1-1"));

    EXPECT_TRUE(PCValNum(" 5-1"));
    EXPECT_TRUE(PCValNum("5-1 "));
    EXPECT_TRUE(PCValNum("5 -1"));
    EXPECT_FALSE(PCValNum("5_1"));
    EXPECT_FALSE(PCValNum("5.1"));
    EXPECT_FALSE(PCValNum("a-12"));
    EXPECT_FALSE(PCValNum("5-1a"));
    EXPECT_FALSE(PCValNum("5-y1"));
    EXPECT_FALSE(PCValNum("5-12\n"));
    EXPECT_FALSE(PCValNum(std::string("5-1\0", 4)));
    EXPECT_FALSE(PCValNum("5-1\xFF"));
}

TEST(ForteTableTest, pitchesByStringAll){
    EXPECT_EQ(pitchesByString(""), PC_INIT_LIST_TR());
    EXPECT_EQ(pitchesByString("  fa osfm   fpgm    sdf    "), PC_INIT_LIST_TR());
    EXPECT_EQ(pitchesByString("0 3 7"), PC_INIT_LIST_TR(0, 3, 7));
    EXPECT_EQ(pitchesByString("9 t e"), PC_INIT_LIST_TR(9, 10, 11));
    EXPECT_EQ(pitchesByString("0, 1,2 6-7"), PC_INIT_LIST_TR(0, 1, 2, 6, 7));
    EXPECT_EQ(pitchesByString("0 10 11 18 36 999"), PC_INIT_LIST_TR(0, 1, 3, 6, 8, 9, 10, 11));
    EXPECT_EQ(pitchesByString("     0 plfp -3 7s, php 9-h uiuaa e  "), PC_INIT_LIST_TR(0, 3, 7, 9, 11));
    EXPECT_EQ(pitchesByString("1112 11 12"), PC_INIT_LIST_TR(0, 1, 2, 11));
    EXPECT_EQ(pitchesByString("101112 10 11 12"), PC_INIT_LIST_TR(0, 1, 2, 10, 11));
}

TEST(ForteTableTest, processForteNumber){
    EXPECT_EQ(processFNumString("5-11"), "5-11");
    EXPECT_EQ(processFNumString("   6-34    "), "6-34");
    EXPECT_EQ(processFNumString(" 7 - 1 8 "), "7-18");
    EXPECT_EQ(processFNumString("4 6"), "46");
    EXPECT_EQ(processFNumString("4 - z29"), "4-z29");
}

TEST(ForteTableTest, idxByNumber){
    int idx;
    idx = PCCalc::forteTable.idxByNumber("3-1");
    EXPECT_EQ(PCCalc::forteTable[idx], PC_INIT_LIST_TR(0, 1, 2));
    
    idx = PCCalc::forteTable.idxByNumber("4-z29");
    ASSERT_TRUE(idx >= 0 && idx <= PCCalc::forteTable.size()) << idx;
    EXPECT_EQ(PCCalc::forteTable[idx], PC_INIT_LIST_TR(0, 1, 3, 7));

    idx = PCCalc::forteTable.idxByNumber("5-Z17");
    ASSERT_TRUE(idx >= 0 && idx <= PCCalc::forteTable.size()) << idx;
    EXPECT_EQ(PCCalc::forteTable[idx], PC_INIT_LIST_TR(0, 1, 3, 4, 8));
    
    idx = PCCalc::forteTable.idxByNumber("bdgsvfeds");
    EXPECT_EQ(idx, PCCalc::PC_INVALID_F_NUMBER);
    
    idx = PCCalc::forteTable.idxByNumber("9-12");
    EXPECT_EQ(PCCalc::forteTable[idx], PC_INIT_LIST_TR(0, 1, 2, 4, 5, 6, 8, 9, 10));

    idx = PCCalc::forteTable.idxByNumber("9-99");
    EXPECT_EQ(idx, PCCalc::PC_WRONG_F_NUMBER);
}

TEST(ForteTableTest, idxBySet){
    int idx;
    PCSet s({0, 1, 2, 6, 7});
    PCPitches v({8, 6, 4, 2});
    PCSetClass c = PCCalc::forteTable[static_cast<int> (0)];

    idx = PCCalc::forteTable.idxBySet({0, 1, 2, 5});
    EXPECT_EQ(PCCalc::forteTable[idx].getForteNumber(), "4-4");

    idx = PCCalc::forteTable.idxBySet({0, 1});
    EXPECT_EQ(idx, PCCalc::PC_WRONG_SET_SIZE);

    idx = PCCalc::forteTable.idxBySet({0, 3, 67});
    EXPECT_EQ(idx, PCCalc::PC_INVALID_SET);

    idx = PCCalc::forteTable.idxBySet(s);
    EXPECT_EQ(PCCalc::forteTable[idx].getForteNumber(), "5-7");

    idx = PCCalc::forteTable.idxBySet(v);
    EXPECT_EQ(PCCalc::forteTable[idx].getForteNumber(), "4-21")<<v<<' '<<idx;

    idx = PCCalc::forteTable.idxBySet(c);
    EXPECT_EQ(PCCalc::forteTable[idx].getForteNumber(), "3-1");
    
    idx = PCCalc::forteTable.idxBySet({10,11,0,3,4,5,6});
    EXPECT_EQ(PCCalc::forteTable[idx].getForteNumber(), "7-7")<<PCPitches({10,11,0,3,4,5,6}).primalise().invert().primalise();

}

TEST(ForteTableTest, operators){
    EXPECT_EQ(PCCalc::forteTable[static_cast<int> (0)], PC_INIT_LIST_TR(0, 1, 2));

    PCSetClass c = PCCalc::forteTable[PCCalc::PC_WRONG_F_NUMBER];
    EXPECT_EQ(c.getForteNumber(), PCCalc::PC_WRONG_IDX);
    EXPECT_EQ(c, PC_INIT_LIST_TR());
    EXPECT_EQ(c.getZMateNumber(), "");

    c = PCCalc::forteTable[209];
    EXPECT_EQ(c.getForteNumber(), PCCalc::PC_WRONG_IDX);
    EXPECT_EQ(c, PC_INIT_LIST_TR());
    EXPECT_EQ(c.getZMateNumber(), "");
}

TEST(ForteTableTest, other){
    EXPECT_EQ(PCCalc::forteTable.size(), 208);
}

} 