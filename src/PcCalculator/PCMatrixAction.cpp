#include "PCMatrixAction.h"
#include "PCContext.h"

#include <algorithm>

AddMatrixToCanvasAction::AddMatrixToCanvasAction(int index) : m_index(index){}

bool AddMatrixToCanvasAction::canCreate(const PCContext &context){
    return context.getMatrixType() != PCCalc::PCMUndefined
        && PCCalc::checkSetSize(static_cast<int>(context.getNormalForm().size()));
}

bool AddMatrixToCanvasAction::execute(PCContext &context){
    if(m_item){
        context.insertAnalysisItem(m_position, *m_item);
        return true;
    }
    if(!canCreate(context)) return false;

    const PCPitches normalForm = context.getNormalForm();
    AnalysisItem item;
    item.type = AnalysisItem::Type::Matrix;
    item.matrixType = static_cast<int>(context.getMatrixType());
    item.pcs.assign(normalForm.begin(), normalForm.end());

    int maxId = 0;
    for(const AnalysisItem &placed : context.getAnalysis().canvas)
        if(placed.type == AnalysisItem::Type::Matrix) maxId = std::max(maxId, placed.refId);
    item.refId = maxId + 1;

    m_position = std::clamp(m_index, 0, static_cast<int>(context.getAnalysis().canvas.size()));
    context.insertAnalysisItem(m_position, item);
    m_item = item;
    return true;
}

void AddMatrixToCanvasAction::cancel(PCContext &context){
    context.removeAnalysisItem(m_position);
}
