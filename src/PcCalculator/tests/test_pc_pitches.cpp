#include "PcCalculator/PCPitches.h"
#include "./pc_calculator_test_defines.h"
#include <gtest/gtest.h>

namespace {

TEST(PCPitchesTest, pcNNorm){
    EXPECT_EQ(PCCalc::pcNNorm(1), 1);
    EXPECT_EQ(PCCalc::pcNNorm(-1), 11);
    EXPECT_EQ(PCCalc::pcNNorm(0), 0);
    EXPECT_EQ(PCCalc::pcNNorm(11), 11);
    EXPECT_EQ(PCCalc::pcNNorm(25), 1);
    EXPECT_EQ(PCCalc::pcNNorm(-13), 11);
}

TEST(PCPitchesTest, Init){
    PCPitches v1({});
    EXPECT_EQ(v1.size(), 0);
    
    PCPitches v2({0, 1, 2});
    EXPECT_EQ(v2.size(), 3);
    for(int i = 0; i < 3; ++i)
        EXPECT_EQ(v2[i], i);

    PCPitches v3({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
    EXPECT_EQ(v3.size(), 12);
    for(int i = 0; i < 12; ++i)
        EXPECT_EQ(v3[i], i);

    PCVector s4{0, 3, 7};
    PCPitches v4(s4);
    EXPECT_EQ(v4.size(), 3);
    for(int i = 0; i < 3; ++i)
        EXPECT_EQ(v4[i], s4[i]);
}

TEST(PCPitchesTest, toString){
    PCPitches pcs;

    EXPECT_EQ(pcs.toString(), "");
    EXPECT_EQ(pcs.toCompactString(), "");

    pcs = {0, 3, 7};
    EXPECT_EQ(pcs.toString(), "0 3 7");
    EXPECT_EQ(pcs.toCompactString(), "037");

    pcs = {0, 7, 10, 11};
    EXPECT_EQ(pcs.toString(), "0 7 t e");
    EXPECT_EQ(pcs.toCompactString(), "07te");

    pcs = {9, 4, 2, 7, 5, 3};
    EXPECT_EQ(pcs.toString(), "9 4 2 7 5 3");
    EXPECT_EQ(pcs.toCompactString(), "942753");

    pcs = {11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
    EXPECT_EQ(pcs.toString(), "e t 9 8 7 6 5 4 3 2 1 0");
    EXPECT_EQ(pcs.toCompactString(), "et9876543210");
}

TEST(PCPitchesTest, Normalize){
    PCPitches v1, v2;
    PCPITCHES_LAMBDA_EQ
    
    v1 = {2, 4, 0, 1, 3};
    v2 = {0, 1, 2, 3, 4};
    run();
    
    v1 = {11, 6, 7};
    v2 = {6, 7, 11};
    run();

    v1 = {10, 7, 4, 1};
    v2 = {1, 4, 7, 10};
    run();

    v1 = {6, 2, 10};
    v2 = {2, 6, 10};
    run();
    
    v1 = {5, 2, 1, 10};
    v2 = {10, 1, 2, 5};
    run();

    v1 = {4, 2, 10, 8};
    v2 = {2, 4, 8, 10};
    run();

    v1 = {1, 6, 10, 2};
    v2 = {10, 1, 2, 6};
    run();

    v1 = {4, 8, 1, 7, 10};
    v2 = {7, 8, 10, 1, 4};
    run();

    v1 = {11, 4, 9, 0, 8};
    v2 = {8, 9, 11, 0, 4};
    run();

    v1 = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    v2 = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    run();
}

TEST(PCPitchesTest, invert){
    PCPitches v;
    EXPECT_EQ(v.invert(), v);

    v = {8};
    EXPECT_EQ(v.invert(), PC_INIT_LIST_TR(4));

    v = {0, 1, 2};
    EXPECT_EQ(v.invert(), PC_INIT_LIST_TR(0, 11, 10));
    EXPECT_EQ(v[0], 0);
    EXPECT_EQ(v[1], 11);
    EXPECT_EQ(v[2], 10);

    
}

TEST(PCPitchesTest, primalise){
    PCPitches v;

    v = {};
    EXPECT_EQ(v.primalise(), PC_INIT_LIST_TR());

    v = {0, 1, 11};
    EXPECT_EQ(v.primalise(), PC_INIT_LIST_TR(0, 1, 2));
    
    v = {10, 4, 11, 5};
    EXPECT_EQ(v.primalise(), PC_INIT_LIST_TR(0, 1, 6, 7));
    
    v = {9, 1, 6, 8, 10};
    EXPECT_EQ(v.primalise(), PC_INIT_LIST_TR(0, 2, 3, 4, 7));

    v = {0, 3, 7};
    EXPECT_EQ(v.primalise(), PC_INIT_LIST_TR(0, 3, 7));
    
    v = {0, 4, 7};
    EXPECT_EQ(v.primalise(), PC_INIT_LIST_TR(0, 3, 7));
}

TEST(PCPitchesTest, Contains){
    PCPitches pcp = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    for(int i=0; i < 12; ++i)
        EXPECT_TRUE(pcp.contains(i));
    pcp = {0, 3, 7};
    EXPECT_TRUE(pcp.contains(0));
    EXPECT_TRUE(pcp.contains(3));
    EXPECT_TRUE(pcp.contains(7));

    EXPECT_FALSE(pcp.contains(2));
    EXPECT_FALSE(pcp.contains(5));
    EXPECT_FALSE(pcp.contains(8));

    EXPECT_FALSE(pcp.contains(52));
    EXPECT_FALSE(pcp.contains(-4));
    EXPECT_FALSE(pcp.contains(12));
}

TEST(PCPitchesTest, AddPc){
    PCPitches v1, v2;
    PCPITCHES_LAMBDA_EQ
    v1 = {0, 1, 2};
    v1.addPc(3);
    v2 = {0, 1, 2, 3};
    run();

    v1 = {3, 4, 5};
    v1.addPc(4);
    v2 = {3, 4, 5};
    run();

    v1 = {};
    v1.addPc(0);
    v1.addPc(1);
    v1.addPc(4);
    v1.addPc(1);
    v2 = {0, 1, 4};
    run();

    v1 = {0, 1, 2};
    v1.addPc({3, 4, 5});
    v2 = {0, 1, 2, 3, 4, 5};
    run();

    v1 = {9, 10, 11};
    v1.addPc({9, 10, 11});
    v2 = {9, 10, 11};
    run();

    v1 = {0, 3, 7};
    v1.addPc({4, 7, 11});
    v2 = {0, 3, 4, 7, 11};
    run();

    v1.addPc({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -52, 64, 84512, 12, -1, 0});
    v2 = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    run();
}

TEST(PCPitchesTest, RemovePc){
    PCPitches v1, v2;
    PCPITCHES_LAMBDA_EQ

    v1 = {0, 1, 2};
    v1.removePc(3);
    v2 = {0, 1, 2};
    run();

    v1.removePc(1);
    v2 = {0, 2};
    run();

    v1.removePc(0);
    v1.removePc(2);
    v2 = {};
    run();

    v1 = {3, 4, 5};
    v1.removePc({6, 7, 8});
    v2 = {3, 4, 5};
    run();

    v1.removePc({4, 5, 6});
    v2 = {3};
    run();
    
    v1 = {0, 1, 4};
    v1.removePc({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
    v2 = {};
    run();
}

TEST(PcPitchesTest, Tn){
    PCPitches v1, v2;
    PCPITCHES_LAMBDA_EQ
    
    v1 = {0};
    v1.Tn(6);
    v2 = {6};
    run();

    v1 = {0, 3, 7};
    v1.Tn(27);
    v2 = {3, 6, 10};
    run();

    v1 = {8, 10, 11};
    v1.Tn(-1);
    v2 = {7, 9, 10};
    run();
}

TEST(PCPitchesTest, compByTn){
    PCPitches v1, v2;
    EXPECT_TRUE(v1.compByTn(v2));
    
    v1 = {0};
    v2 = {6};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {0, 3, 7};
    v2 = {6, 9, 1};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {0, 2, 3, 7};
    v2 = {0, 2, 3, 7};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {0, 1, 3, 6, 7};
    v2 = {2, 6, 0, 5, 11};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {1, 3, 7, 2, 6, 8};
    v2 = {2, 7, 3, 8, 4, 9};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {0, 3, 7};
    v2 = {0, 3, 6, 7};
    EXPECT_FALSE(v1.compByTn(v2));

    v1 = {0, 3, 7};
    v2 = {6, 9, 2};
    EXPECT_FALSE(v1.compByTn(v2));

    v1 = {0, 1, 2, 6};
    v2 = {0, 4, 5, 6};
    EXPECT_FALSE(v1.compByTn(v2));

    v1 = {0, 1, 2, 3, 6};
    v2 = {11, 0, 1, 2, 6};
    EXPECT_FALSE(v1.compByTn(v2));

    v1 = {0, 1, 2, 5, 6, 7};
    v2 = {0, 11, 10, 7, 6, 4};
    EXPECT_FALSE(v1.compByTn(v2));
}

TEST(PCPitchesTest, compByIn){
    PCPitches v1, v2;
    EXPECT_TRUE(v1.compByTn(v2));
    
    v1 = {0};
    v2 = {6};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {0, 3, 7};
    v2 = {6, 9, 1};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {0, 2, 3, 7};
    v2 = {0, 2, 3, 7};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {0, 1, 3, 6, 7};
    v2 = {2, 6, 0, 5, 11};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {1, 3, 7, 2, 6, 8};
    v2 = {2, 7, 3, 8, 4, 9};
    EXPECT_TRUE(v1.compByTn(v2));

    v1 = {0, 3, 7};
    v2 = {0, 3, 6, 7};
    EXPECT_FALSE(v1.compByTn(v2));

    v1 = {0, 3, 7};
    v2 = {6, 9, 2};
    EXPECT_FALSE(v1.compByTn(v2));

    v1 = {0, 1, 2, 6};
    v2 = {0, 4, 5, 6};
    EXPECT_FALSE(v1.compByTn(v2));

    v1 = {0, 1, 2, 3, 6};
    v2 = {11, 0, 1, 2, 6};
    EXPECT_FALSE(v1.compByTn(v2));

    v1 = {0, 1, 2, 5, 6, 7};
    v2 = {0, 11, 10, 7, 6, 4};
    EXPECT_FALSE(v1.compByTn(v2));
}

TEST(PCPitchesTest, filledPCPitches){
    PCPitches pcs = PCPitches::filledPCPitches();
    EXPECT_EQ(pcs.size(), 12);
    for(int i=0; i < 12;)
        EXPECT_TRUE(pcs.contains(i++));
}

TEST(PCPitchesTest, OperatorAssignment){
    PCPitches v;
    EXPECT_EQ(v.size(), 0);

    v = {0, 1, 2};
    EXPECT_EQ(v.size(), 3);
    for(int i=0; i < 3; ++i)
        EXPECT_EQ(v[i], i);

    PCVector s = {2, 4, 6, 8};
    v = s;
    EXPECT_EQ(v.size(), 4);
    for(int i = 0; i < 4; ++i)
        EXPECT_EQ(v[i], (i+1)*2);

    PCPitches v2 = {11, 10, 9, 8, 7};
    v = v2;
    EXPECT_EQ(v.size(), 5);
    for(int i = 0; i < 5; ++i)
        EXPECT_EQ(v[i], 11-i);
}

TEST(PCPitchesTest, OperatorEq){
    PCPitches v1, v2;
    int it = 0;
    auto eq = [&]{
        EXPECT_EQ(v1, v2) <<"Fall at it = "<<it<<"\n"<<v1<<" ≠ "<<v2;
        ++it;
    };
    
    auto ne = [&]{
        EXPECT_NE(v1, v2) <<"Fall at it = "<<it<<"\n"<<v1<<" = "<<v2;
        ++it;
    };

    v1 = {};
    v2 = {};
    eq();

    v1 = {0, 3, 7};
    v2 = {0, 3, 7};
    eq();
    
    v1 = PCVector{0, 4, 8};
    v2 = {4, 0, 8};
    eq();
    
    v1 = PCPitches{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    v2 = {11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
    eq();

    v1 = {0};
    v2 = {1};
    ne();
    
    v1 = {0, 1};
    v2 = {0, 1, 2};
    ne();

    v1 = {0, 3, 7};
    v2 = {0, 9, 5};
    ne();
    
    v1 = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    v2 = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11};
    ne();
}
}