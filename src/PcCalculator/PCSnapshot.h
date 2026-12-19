#pragma once
#include <vector>
#include "PCDefines.h"
#include "PdfState.h"
#include "MidiState.h"
#include "AnalysisState.h"

struct PCResultRecord{
    int id = 0;
    PCVector pcs;
    PCString description;
};

struct PCSnapshot{
    PCVector set;
    PCString userSetInput;
    PCString userForteNumberInput;
    PCCalc::MatrixType matrixType {PCCalc::PCMUndefined};
    PCCalc::SetType subsetsType {PCCalc::PCstUNDEFINED};
    PCCalc::SetType supsetsType {PCCalc::PCstUNDEFINED};
    std::vector<PCResultRecord> results;
    int nextResultId = 1;
    PdfState pdf;
    PdfStyle pdfStyle;
    MidiState midi;
    AnalysisState analysis;
};
