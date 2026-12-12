#include "PcCalculator/PCSetClass.h"
#include "./pc_calculator_test_defines.h"
#include "PcCalculator/ForteTable.h"

#include <gtest/gtest.h>

namespace {
TEST(PCSetClassTest, Init){
    PCSetClass c1 = PCSetClass({0, 1, 2}, "3-1");
    EXPECT_EQ(c1, PCPitches({0, 1, 2}));
    EXPECT_EQ(c1.getForteNumber(), "3-1");
    EXPECT_EQ(c1.getZMateNumber(), "");

    PCSetClass c2 = PCSetClass({0, 1, 3, 7}, "4-Z29", "4-Z15");
    PCSetClass c3(c2);
    EXPECT_EQ(c3, PCPitches({0, 1, 3, 7}));
    EXPECT_EQ(c3.getForteNumber(), "4-Z29");
    EXPECT_EQ(c3.getZMateNumber(), "4-Z15");

    PCSetClass c4({0, 1, 2, 3, 4, 6, 7, 9, 10}, "9-10", "");
    EXPECT_EQ(c4, PC_INIT_LIST_TR(0, 1, 2, 3, 4, 6, 7, 9, 10));
    EXPECT_EQ(c4.getForteNumber(), "9-10");
    EXPECT_EQ(c4.getZMateNumber(), "");
}

TEST(PCSetClassTest, OperatorEq){
    PCSetClass c1({0, 1, 2}, "3-1");
    PCSetClass c2({0, 1, 2}, "Some wrong text", "yet another wrong text");
    EXPECT_EQ(c1, c2);

    PCSetClass c3({0, 1, 3, 7}, "4-Z29", "4-Z15");
    PCSetClass c4({6, 7, 9}, "4-Z29", "4-Z15");
    EXPECT_NE(c3, c4);

    PCSetClass c5({0, 1, 4}, "3-3");
    PCSetClass c6({8, 9, 0}, "3-3");
    EXPECT_NE(c5, c6);
}

TEST(PCSetClassTest, compByTn){
    PCSetClass c = PCCalc::forteTable.getSetClassByNum("3-11");
    const PCPitches ex1({0, 1, 2});
    const PCPitches ex2({3, 6, 10});
    const PCPitches ex3({4, 7, 0});
    const PCPitches ex4({11, 0, 1});
    const PCPitches ex5({6, 8, 9, 11});
    
    EXPECT_FALSE(c.compByTn(ex1));
    EXPECT_TRUE(c.compByTn(ex2));
    EXPECT_FALSE(c.compByTn(ex3));
    EXPECT_FALSE(c.compByTn(ex4));
    EXPECT_FALSE(c.compByTn(ex5));
    
    c = PCCalc::forteTable("3-1");
    EXPECT_TRUE(c.compByTn(ex1));
    EXPECT_FALSE(c.compByTn(ex2));
    EXPECT_FALSE(c.compByTn(ex3));
    EXPECT_TRUE(c.compByTn(ex4));
    EXPECT_FALSE(c.compByTn(ex5));

    c = PCCalc::forteTable("4-10");
    EXPECT_FALSE(c.compByTn(ex1));
    EXPECT_FALSE(c.compByTn(ex2));
    EXPECT_FALSE(c.compByTn(ex3));
    EXPECT_FALSE(c.compByTn(ex4));
    EXPECT_TRUE(c.compByTn(ex5));
}

TEST(PSetClassTest, compByIn){
    PCSetClass c = PCCalc::forteTable.getSetClassByNum("3-11");
    const PCPitches ex1({0, 11, 10});
    const PCPitches ex2({9, 6, 2});
    const PCPitches ex3({8, 5, 0});
    const PCPitches ex4({1, 0, 11});
    const PCPitches ex5({6, 4, 3, 1});
    
    EXPECT_FALSE(c.compByIn(ex1));
    EXPECT_TRUE(c.compByIn(ex2));
    EXPECT_FALSE(c.compByIn(ex3));
    EXPECT_FALSE(c.compByIn(ex4));
    EXPECT_FALSE(c.compByIn(ex5));
    
    c = PCCalc::forteTable("3-1");
    EXPECT_TRUE(c.compByIn(ex1));
    EXPECT_FALSE(c.compByIn(ex2));
    EXPECT_FALSE(c.compByIn(ex3));
    EXPECT_TRUE(c.compByIn(ex4));
    EXPECT_FALSE(c.compByIn(ex5));

    c = PCCalc::forteTable("4-10");
    EXPECT_FALSE(c.compByIn(ex1));
    EXPECT_FALSE(c.compByIn(ex2));
    EXPECT_FALSE(c.compByIn(ex3));
    EXPECT_FALSE(c.compByIn(ex4));
    EXPECT_TRUE(c.compByIn(ex5));
}
}
