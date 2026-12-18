#pragma once
#include <vector>
#include "PCDefines.h"

struct AnalysisTextBlock{
    int id = 0;
    PCString text;
};

struct AnalysisItem{
    enum class Type{ Result, Text };

    Type type = Type::Result;
    int refId = 0;

    bool operator==(const AnalysisItem &other) const{
        return type == other.type && refId == other.refId;
    }
};

struct AnalysisState{
    std::vector<AnalysisTextBlock> texts;
    std::vector<AnalysisItem> canvas;
    int nextTextId = 1;
};
