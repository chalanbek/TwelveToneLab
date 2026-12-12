#include "PcCalculator/PCSet.h"
#include "PcCalculator/ForteTable.h"
#include "./pc_calculator_test_defines.h"

#include <gtest/gtest.h>
#include <algorithm>

namespace {
auto f = [](int v){int res{1}; for(int i=1; i <= v;) res*=i++; return res;};

TEST(PCSetTest, Init){
    PCSet set1;
    EXPECT_EQ(set1.size(), 0);

    PCSet set2("3-1");
    EXPECT_EQ(set2.size(), 3);

    PCSet set3({0, 1, 2});
    EXPECT_EQ(set3.size(), 3);

    EXPECT_EQ(set2, set3);

    PCSet set4({0, 1, 2, 85, -1, 42, 2, 1});
    EXPECT_EQ(set4.size(), 3);
}

TEST(PCSetTest, AddPc){
    PCSet set1;
    EXPECT_EQ(set1, PC_INIT_LIST_TR());

    set1.addPc(0);
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0));

    set1.addPc({1, 2});
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 1, 2));
    
    PCPitches pcp({1, 2, 3});
    set1.addPc(pcp);
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 1, 2, 3));

    PCSet set2({2, 3, 4, 5});
    set1.addPc(set2);
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 1, 2, 3, 4, 5));
    
    set1.addPc({-3, 42, 8456, 0, 5, 999});
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 1, 2, 3, 4, 5));

    for(int i=6; i < 12; ++i)
        set2.addPc(i);
    set1.addPc(set2);
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11));
}

TEST(PCSetTest, RemovePc){
    PCSet set1({0, 3, 7, 10});
    set1.removePc(10);
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 3, 7));

    set1.removePc({0, 3});
    EXPECT_EQ(set1, PC_INIT_LIST_TR(7));

    set1.removePc({7});
    EXPECT_EQ(set1, PC_INIT_LIST_TR());

    PCSet set2({0, 2, 4, 6, 8, 10});
    set2.removePc({52, 84, -1, 0});
    EXPECT_EQ(set2, PC_INIT_LIST_TR(2, 4, 6, 8, 10));
    
    set2.removePc({0, 1, 2, 3});
    EXPECT_EQ(set2, PC_INIT_LIST_TR(4, 6, 8, 10));
    
    for(int i=-6; i < 6; ++i)
        set2.removePc(i);
    
    EXPECT_EQ(set2, PC_INIT_LIST_TR(6, 8, 10));
    
    set2.removePc({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
    EXPECT_EQ(set2, PC_INIT_LIST_TR());
}

TEST(PCSetTest, Tn){
    PCSet set1({0, 3, 7});
    set1.Tn(3);
    EXPECT_EQ(set1, PC_INIT_LIST_TR(3, 6, 10));
    set1.Tn(4);
    EXPECT_EQ(set1, PC_INIT_LIST_TR(7, 10, 2));
    set1.Tn(5);
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 3, 7));

    PCSet set2({3, 5, 7, 9});
    set2.Tn(85);
    EXPECT_EQ(set2, PC_INIT_LIST_TR(4, 6, 8, 10));
    set2.Tn(-3);
    EXPECT_EQ(set2, PC_INIT_LIST_TR(1, 3, 5, 7));
    set2.Tn(-25);
    EXPECT_EQ(set2, PC_INIT_LIST_TR(0, 2, 4, 6));
    
    PCSet set3({0, 1, 6, 9});
    set3.setTn(6);
    EXPECT_EQ(set3, PC_INIT_LIST_TR(6, 7, 0, 3));
    set3.setTn(9);
    EXPECT_EQ(set3, PC_INIT_LIST_TR(9, 10, 3, 6));

    set3.setTn(0);
    EXPECT_EQ(set3, PC_INIT_LIST_TR(0, 1, 6, 9));
}

TEST(PCSetTest, TI){
    PCSet s;

    s = {};
    EXPECT_EQ(s, s.TI());
    
    s = {0, 4, 8};
    EXPECT_EQ(s, s.TI());
    s = {0, 4, 8};
    EXPECT_EQ(s, s.TI(4));
    s = {0, 4, 8};
    EXPECT_EQ(s, s.TI(8));
    
    s = {0, 3, 6, 9};
    EXPECT_EQ(s, s.TI());
    s = {0, 3, 6, 9};
    EXPECT_EQ(s, s.TI(3));
    s = {0, 3, 6, 9};
    EXPECT_EQ(s, s.TI(6));
    s = {0, 3, 6, 9};
    EXPECT_EQ(s, s.TI(9));
    
    s = {0, 2, 3, 4, 5, 7};
    EXPECT_EQ(s.TI(), PC_INIT_LIST_TR(5,7,8,9,10,0));
    s = {0, 2, 3, 4, 5, 7};
    EXPECT_EQ(s.TI(1), PC_INIT_LIST_TR(6,8,9,10,11,1));
}

TEST(PCSetTest, fillICVector){
    ICVector v, ve;
    PCSet s1({0, 3, 7});
    PCSet s2({0, 3, 10, 1, 6});
    PCSet s3({0, 1, 2, 4, 5, 6, 8, 9, 10});
    PCSet s4({0, 1, 3, 7});
    PCSet s5({0, 1, 4, 6});

    v = s1.fillICVector();
    EXPECT_EQ(v, ICVECTOR_TR(0, 0, 1, 1, 1, 0));

    s2.fillICVector(v);
    EXPECT_EQ(v, ICVECTOR_TR(1, 2, 3, 1, 2, 1));

    v = s3.fillICVector(v);
    EXPECT_EQ(v, ICVECTOR_TR(6, 6, 6, 9, 6, 3));

    v = s4.fillICVector();
    ve = s5.fillICVector();
    EXPECT_EQ(v, ve);
}

TEST(PCSetTest, getPrimeForm){
    PCSet s;

    s = {0, 1, 11};
    EXPECT_EQ(s.getPrimeForm(), PC_INIT_LIST_TR(0, 1, 2));
    
    s = {10, 4, 11, 5};
    EXPECT_EQ(s.getPrimeForm(), PC_INIT_LIST_TR(0, 1, 6, 7));
    
    s = {9, 1, 6, 8, 10};
    EXPECT_EQ(s.getPrimeForm(), PC_INIT_LIST_TR(0, 2, 3, 4, 7));
}

TEST(PCSetTest, getNormalForm){
    PCSet s;
    PCPitches res;

    res = s.getNormalForm();
    EXPECT_EQ(res.size(), 0);

    s = {0, 1, 11};
    res = s.getNormalForm();
    ASSERT_EQ(res.size(), 3);
    EXPECT_EQ(res[0], 11);
    EXPECT_EQ(res[1], 0);
    EXPECT_EQ(res[2], 1);
    
    s = {10, 4, 11, 5};
    res = s.getNormalForm();
    ASSERT_EQ(res.size(), 4);
    EXPECT_EQ(res[0], 4);
    EXPECT_EQ(res[1], 5);
    EXPECT_EQ(res[2], 10);
    EXPECT_EQ(res[3], 11);
    
    s = {9, 1, 6, 8, 10};
    res = s.getNormalForm();
    ASSERT_EQ(res.size(), 5);
    EXPECT_EQ(res[0], 6);
    EXPECT_EQ(res[1], 8);
    EXPECT_EQ(res[2], 9);
    EXPECT_EQ(res[3], 10);
    EXPECT_EQ(res[4], 1);
}

TEST(PCSetTest, adjustByNumber){
    PCSet s;
    s.adjustSetByNumber("5-15");
    EXPECT_EQ(s, PC_INIT_LIST_TR(0,1,2,6,8));

    s.adjustSetByNumber("6-z12");
    EXPECT_EQ(s, PC_INIT_LIST_TR(0,1,2,4,6,7));
     
    int res = s.adjustSetByNumber("lfvshblv");
    EXPECT_EQ(s, PC_INIT_LIST_TR(0,1,2,4,6,7));
    EXPECT_EQ(res, PCCalc::PC_INVALID_F_NUMBER);
    
    res = s.adjustSetByNumber("6-60");
    EXPECT_EQ(s, PC_INIT_LIST_TR(0,1,2,4,6,7));
    EXPECT_EQ(res, PCCalc::PC_WRONG_F_NUMBER);
}

TEST(PCSetTest, adjustBySet){
    PCSet s;
    int res;

    res = s.adjustNumberBySet();
    EXPECT_EQ(res, PCCalc::PC_WRONG_SET_SIZE)<<s;

    s.addPc(0);
    res = s.adjustNumberBySet();
    EXPECT_EQ(res, PCCalc::PC_WRONG_SET_SIZE)<<s;
    
    s.addPc(1);
    res = s.adjustNumberBySet();
    EXPECT_EQ(res, PCCalc::PC_WRONG_SET_SIZE)<<s;
    
    s.addPc(5);
    res = s.adjustNumberBySet();
    EXPECT_EQ(res, 3)<<s;
    
    s = PCPitches::filledPCPitches();
    res = s.adjustNumberBySet();
    EXPECT_EQ(res, PCCalc::PC_WRONG_SET_SIZE)<<s;

    s = {7, 8, 11};
    res = s.adjustNumberBySet();
    EXPECT_EQ(res, 2)<<s;

    s = {9, 7, 4};
    res = s.adjustNumberBySet();
    EXPECT_EQ(res, 6)<<s;
}

TEST(PCSetTest, size){
    PCSet set;
    EXPECT_EQ(set.size(), 0);

    set = {0};
    EXPECT_EQ(set.size(), 1);

    set = {0, 3, 7};
    EXPECT_EQ(set.size(), 3);

    set = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};
    EXPECT_EQ(set.size(), 12);
}

TEST(PCSet, Contains){
    PCSet s("3-11");
    EXPECT_TRUE(s.contains(0));
    EXPECT_TRUE(s.contains(3));
    EXPECT_TRUE(s.contains(7));

    
}

TEST(PCSetTest, subSets){
    PCSet s("3-11");
    std::vector<PCSet> res;

    res = s.subSets(3);
    ASSERT_EQ(res.size(), 1);
    EXPECT_EQ(res[0], PC_INIT_LIST_TR(0, 3, 7));

    s = {5, 7, 8, 10, 11};
    res = s.subSets(4);
    ASSERT_EQ(res.size(), 5);
    
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(5, 7, 8, 10)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(5, 7, 8, 11)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(5, 7, 10, 11)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(5, 8, 10, 11)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(7, 8, 10, 11)), res.end());

    for(int i=3; i <= 9; ++i){
        for(int j=3; j <= i; ++j){
            s.adjustSetByNumber(std::to_string(i)+"-1");
            res = s.subSets(j);
            EXPECT_EQ(res.size(), f(i) / (f(j) * f(i-j)))<<"i: "<<i<<"; j: "<<j<<" ; C: "<<f(i) / (f(j) * f(i-j));
        }
    }
}

TEST(PCSetTest, supSets){
    PCSet s("3-11");
    std::vector<PCSet> res;

    for(int i=-12; i < 18; ++i){
        if(PCCalc::checkPcVal(i)) continue;
        EXPECT_EQ(s.supSets(i).size(), 0);
    }

    res = s.supSets(4);
    ASSERT_EQ(res.size(), 9);
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 1)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 2)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 4)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 5)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 6)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 8)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 9)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 10)), res.end());
    EXPECT_NE(std::find(res.begin(), res.end(), PC_INIT_LIST_TR(0, 3, 7, 11)), res.end());


    for(int i=3; i <= 9; ++i){
        for(int j=3; j <= i; ++j){
            s.adjustSetByNumber(std::to_string(j)+"-1");
            res = s.supSets(i);
            EXPECT_EQ(res.size(), f(12-j) / (f(i-j) * f(12-i)))<<"i: "<<i<<"; j: "<<j<<" ; C: "<<f(i) / (f(j) * f(i-j));
        }
    }
}

TEST(PCSetTest, operatorSum){
    PCSet s1({0, 3, 7});
    PCSet s2({0, 4, 7});
    EXPECT_EQ(s1+s2, PC_INIT_LIST_TR(0, 3, 4, 7));

    PCSet s3({0, 1, 2});
    PCSet s4({3, 4, 5});
    EXPECT_EQ(s3+s4, PC_INIT_LIST_TR(0, 1, 2, 3, 4, 5));

    PCSet s5;
    PCSet s6({0, 3, 7});
    EXPECT_EQ(s5 + s6, s1);
}

TEST(PCSetTest, operatorPlEq){
    PCSet set1;
    PCSet set2({3, 6, 10});
    PCPitches v({0, 6, 11});

    set1 += {0, 3, 7};
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 3, 7));

    set1 += set2;
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 3, 6, 7, 10));

    set1 += v;
    EXPECT_EQ(set1, PC_INIT_LIST_TR(0, 3, 6, 7, 10, 11));
    EXPECT_EQ((PCSet({5, 7, 8, 10})), (PCPitches({5, 7, 8, 10})));
}
}
