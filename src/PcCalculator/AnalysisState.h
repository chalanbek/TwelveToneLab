#pragma once
#include <vector>
#include "PCDefines.h"

struct AnalysisTextBlock{
    int id = 0;
    PCString text;
};

/**
 * @brief A block placed on the analysis canvas.
 * Result and text blocks refer to a recorded result or a text block by refId.
 * A matrix block is self-contained: refId is only its identifier among the matrix blocks of the canvas,
 * matrixType and pcs describe the matrix it shows.
 */
struct AnalysisItem{
    enum class Type{ Result, Text, Matrix };

    Type type = Type::Result;
    int refId = 0;
    int matrixType = -1;
    PCVector pcs;

    bool operator==(const AnalysisItem &other) const{
        return type == other.type && refId == other.refId
            && matrixType == other.matrixType && pcs == other.pcs;
    }
};

struct AnalysisState{
    std::vector<AnalysisTextBlock> texts;
    std::vector<AnalysisItem> canvas;
    int nextTextId = 1;
};
