#include "PcCalculator/PCMatrix.h"
#include "PcCalculator/ForteTable.h"

#include <gtest/gtest.h>

namespace{
TEST(PCMatrixTest, tMatrixCalculate){
    PCMatrix m;
    PCMatrixData om;
    PCPitches pcs;
    m.setType(PCCalc::PCMT);

    pcs = {0, 1};
    EXPECT_EQ(m.calculate(pcs).size(), 0);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR());
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR());

    pcs.addPc(2);
    EXPECT_EQ(m.calculate(pcs).size(), 3);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 1, 2));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 1, 2));

    pcs = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    EXPECT_EQ(m.calculate(pcs).size(), 0);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR());
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR());

    pcs = PCCalc::forteTable.getSetClassByNum("3-11");
    om = {
        {0, 3, 7},
        {9, 0, 4},
        {5, 8, 0}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 3, 7));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 3, 7));
    
    pcs = PCCalc::forteTable.getSetClassByNum("6-z43");
    om = {
        {0, 1, 2, 5, 6, 8},
        {11, 0, 1, 4, 5, 7},
        {10, 11, 0, 3, 4, 6},
        {7, 8, 9, 0, 1, 3},
        {6, 7, 8, 11, 0, 2},
        {4, 5, 6, 9, 10, 0}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 1, 2, 5, 6, 8));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 1, 2, 5, 6, 8));

    pcs = {6, 7, 10, 2};
    om = {
        {0, 1, 4, 8},
        {11, 0, 3, 7},
        {8, 9, 0, 4},
        {4, 5, 8, 0}
    }; 
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(6, 7, 10, 2));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(6, 7, 10, 2));
}

TEST(PCMatrixTest, iMatrixCalculate){
    PCMatrix m;
    PCMatrixData om;
    PCPitches pcs;
    m.setType(PCCalc::PCMI);

    pcs = {0, 1};
    EXPECT_EQ(m.calculate(pcs).size(), 0);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR());
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR());

    pcs.addPc(2);
    EXPECT_EQ(m.calculate(pcs).size(), 3);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 1, 2));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 1, 2));

    pcs = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    EXPECT_EQ(m.calculate(pcs).size(), 0);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR());
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR());

    pcs = PCCalc::forteTable.getSetClassByNum("3-11");
    om = {
        {0, 3, 7},
        {3, 6, 10},
        {7, 10, 2}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 3, 7));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 3, 7));
    
    pcs = PCCalc::forteTable.getSetClassByNum("6-z43");
    om = {
        {0, 1, 2, 5, 6, 8},
        {1, 2, 3, 6, 7, 9},
        {2, 3, 4, 7, 8, 10},
        {5, 6, 7, 10, 11, 1},
        {6, 7, 8, 11, 0, 2},
        {8, 9, 10, 1, 2, 4}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 1, 2, 5, 6, 8));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 1, 2, 5, 6, 8));

    pcs = PCCalc::forteTable.getSetClassByNum("4-19").Tn(6);
    om = {
        {0, 1, 4, 8},
        {1, 2, 5, 9},
        {4, 5, 8, 0},
        {8, 9, 0, 4}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(6, 7, 10, 2));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(6, 7, 10, 2));

    pcs = {8, 6, 4, 2};
    om = {
        {4, 6, 8, 10},
        {6, 8, 10, 0},
        {8, 10, 0, 2},
        {10, 0, 2, 4}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(2, 4, 6, 8));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(2, 4, 6, 8));
}

TEST(PCMatrixTest, tyInvMatrixCalculate){
    PCMatrix m;
    PCMatrixData om;
    PCPitches pcs;
    m.setType(PCCalc::PCMTyInv);

    pcs = {0, 1};
    EXPECT_EQ(m.calculate(pcs).size(), 0);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR());
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR());

    pcs.addPc(2);
    EXPECT_EQ(m.calculate(pcs).size(), 3);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 1, 2));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 11, 10));

    pcs = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    EXPECT_EQ(m.calculate(pcs).size(), 0);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR());
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR());

    pcs = PCCalc::forteTable.getSetClassByNum("3-11");
    om = {
        {7, 10, 2},
        {3, 6, 10},
        {0, 3, 7}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 3, 7));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 9, 5));

    pcs = PCCalc::forteTable.getSetClassByNum("6-z43");
    om = {
        {8, 9, 10, 1, 2, 4},
        {6, 7, 8, 11, 0, 2},
        {5, 6, 7, 10, 11, 1},
        {2, 3, 4, 7, 8, 10},
        {1, 2, 3, 6, 7, 9},
        {0, 1, 2, 5, 6, 8}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 1, 2, 5, 6, 8));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 11, 10, 7, 6, 4));

    pcs = PCCalc::forteTable.getSetClassByNum("4-19").Tn(6);
    om = {
        {4, 5, 8, 0},
        {1, 2, 5, 9},
        {0, 1, 4, 8},
        {8, 9, 0, 4}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(6, 7, 10, 2));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(6, 5, 2, 10));

    pcs = {8, 6, 4, 2};
    om = {
        {10, 0, 2, 4},
        {8, 10, 0, 2},
        {6, 8, 10, 0},
        {4, 6, 8, 10}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(2, 4, 6, 8));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(10, 8, 6, 4));
}

TEST(PCMatrixTest, iyInvMatrixCalculate){
    PCMatrix m;
    PCMatrixData om;
    PCPitches pcs;
    m.setType(PCCalc::PCMIyInv);

    pcs = {0, 1};
    EXPECT_EQ(m.calculate(pcs).size(), 0);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR());
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR());

    pcs.addPc(2);
    EXPECT_EQ(m.calculate(pcs).size(), 3);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 1, 2));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 11, 10));

    pcs = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    EXPECT_EQ(m.calculate(pcs).size(), 0);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR());
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR());

    pcs = PCCalc::forteTable.getSetClassByNum("3-11");
    om = {
        {5, 8, 0},
        {9, 0, 4},
        {0, 3, 7}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 3, 7));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 9, 5));

    pcs = PCCalc::forteTable.getSetClassByNum("6-z43");
    om = {
        {4, 5, 6, 9, 10, 0},
        {6, 7, 8, 11, 0, 2},
        {7, 8, 9, 0, 1, 3},
        {10, 11, 0, 3, 4, 6},
        {11, 0, 1, 4, 5, 7},
        {0, 1, 2, 5, 6, 8}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(0, 1, 2, 5, 6, 8));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(0, 11, 10, 7, 6, 4));

    pcs = PCCalc::forteTable.getSetClassByNum("4-19").Tn(6);
    om = {
        {8, 9, 0, 4},
        {11, 0, 3, 7},
        {0, 1, 4, 8},
        {4, 5, 8, 0}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(6, 7, 10, 2));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(6, 5, 2, 10));

    pcs = {8, 6, 4, 2};
    om = {
        {6, 8, 10, 0},
        {8, 10, 0, 2},
        {10, 0, 2, 4},
        {0, 2, 4, 6}
    };
    EXPECT_EQ(m.calculate(pcs), om);
    EXPECT_EQ(m.getX(), PC_INIT_LIST_TR(2, 4, 6, 8));
    EXPECT_EQ(m.getY(), PC_INIT_LIST_TR(10, 8, 6, 4));
}
}