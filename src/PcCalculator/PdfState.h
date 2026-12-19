#pragma once
#include <vector>
#include "PCDefines.h"

struct PdfMark{
    enum class Type{ Rectangle, Text };

    Type type = Type::Rectangle;
    int page = 0;
    double x = 0;
    double y = 0;
    double width = 0;
    double height = 0;
    PCString text;
    unsigned int color = 0xff000000u;
    int size = 1;
};

struct PdfState{
    PCString path;
    PCBytesPtr data;
    std::vector<PdfMark> marks;
};

struct PdfStyle{
    unsigned int color = 0xff000000u;
    int lineWidth = 2;
    int fontSize = 14;

    bool operator==(const PdfStyle &other) const{
        return color == other.color && lineWidth == other.lineWidth && fontSize == other.fontSize;
    }
};
