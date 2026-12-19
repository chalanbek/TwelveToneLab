#include "PCAction.h"
#include "PCContext.h"

#include <algorithm>

namespace {
bool validIndex(const PCContext &context, int index){
    return index >= 0 && index < static_cast<int>(context.getResults().size());
}

bool sameBytes(const PCBytesPtr &a, const PCBytesPtr &b){
    if(!a || !b) return !a && !b;
    return a == b || *a == *b;
}
}

bool PCSetAction::execute(PCContext &context){
    m_previousInput = context.getUserSetInput();
    const PCString previousNumber = context.getUserForteNuberInput();
    apply(context);
    return context.getUserSetInput() != m_previousInput
        || context.getUserForteNuberInput() != previousNumber;
}

void PCSetAction::cancel(PCContext &context){
    context.processUserSetInput(m_previousInput);
}

ApplySetInputAction::ApplySetInputAction(const PCString &input) : m_input(input){}
void ApplySetInputAction::apply(PCContext &context){ context.processUserSetInput(m_input); }

ApplyForteNumberAction::ApplyForteNumberAction(const PCString &number) : m_number(number){}
void ApplyForteNumberAction::apply(PCContext &context){ context.processUserNumberInput(m_number); }

ApplyCheckBoxesAction::ApplyCheckBoxesAction(const PCVector &pcs) : m_pcs(pcs){}
void ApplyCheckBoxesAction::apply(PCContext &context){ context.processUserCheckBoxesInput(m_pcs); }

AddPcAction::AddPcAction(int pc) : m_pc(pc){}
void AddPcAction::apply(PCContext &context){ context.addPc(m_pc); }

RemovePcAction::RemovePcAction(int pc) : m_pc(pc){}
void RemovePcAction::apply(PCContext &context){ context.removePc(m_pc); }

TransposeAction::TransposeAction(int steps) : m_steps(steps % 12){}
void TransposeAction::apply(PCContext &context){ context.transpose(m_steps); }

void InvertAction::apply(PCContext &context){ context.invert(); }

void ZMateAction::apply(PCContext &context){ context.applyZMate(); }

void ClearSetAction::apply(PCContext &context){ context.processUserSetInput(PCString()); }

bool RecordResultAction::execute(PCContext &context){
    if(m_result){
        context.insertResult(static_cast<int>(context.getResults().size()), *m_result);
        return true;
    }
    const PCResult *created = context.addResult();
    if(!created) return false;
    m_result = *created;
    return true;
}

void RecordResultAction::cancel(PCContext &context){
    context.removeResult(static_cast<int>(context.getResults().size()) - 1);
}

DeleteResultAction::DeleteResultAction(int index) : m_index(index){}

bool DeleteResultAction::execute(PCContext &context){
    if(!validIndex(context, m_index)) return false;
    m_removed = context.getResults()[static_cast<size_t>(m_index)];
    context.removeResult(m_index);
    return true;
}

void DeleteResultAction::cancel(PCContext &context){
    if(m_removed) context.insertResult(m_index, *m_removed);
}

MoveResultAction::MoveResultAction(int from, int to) : m_from(from), m_to(to){}

bool MoveResultAction::execute(PCContext &context){
    if(m_from == m_to || !validIndex(context, m_from) || !validIndex(context, m_to)) return false;
    context.moveResult(m_from, m_to);
    return true;
}

void MoveResultAction::cancel(PCContext &context){
    context.moveResult(m_to, m_from);
}

EditDescriptionAction::EditDescriptionAction(int index, const PCString &description)
    : m_index(index), m_description(description){}

bool EditDescriptionAction::execute(PCContext &context){
    if(!validIndex(context, m_index)) return false;
    m_previousDescription = context.getResults()[static_cast<size_t>(m_index)].getDesription();
    if(m_previousDescription == m_description) return false;
    context.setResultDescription(m_index, m_description);
    return true;
}

void EditDescriptionAction::cancel(PCContext &context){
    context.setResultDescription(m_index, m_previousDescription);
}

ReplacePdfAction::ReplacePdfAction(const PCString &path, PCBytesPtr data) : m_path(path), m_data(std::move(data)){}

bool ReplacePdfAction::execute(PCContext &context){
    const PdfState &current = context.getPdf();
    if(current.path == m_path && sameBytes(current.data, m_data)) return false;
    m_previous = current;
    context.setPdf(PdfState{m_path, m_data, {}});
    return true;
}

void ReplacePdfAction::cancel(PCContext &context){
    context.setPdf(m_previous);
}

AddPdfMarkAction::AddPdfMarkAction(const PdfMark &mark) : m_mark(mark){}

bool AddPdfMarkAction::execute(PCContext &context){
    if(context.getPdf().path.empty()) return false;
    context.addPdfMark(m_mark);
    return true;
}

void AddPdfMarkAction::cancel(PCContext &context){
    context.removeLastPdfMark();
}

SetPdfStyleAction::SetPdfStyleAction(const PdfStyle &style) : m_style(style){}

bool SetPdfStyleAction::execute(PCContext &context){
    if(context.getPdfStyle() == m_style) return false;
    m_previous = context.getPdfStyle();
    context.setPdfStyle(m_style);
    return true;
}

void SetPdfStyleAction::cancel(PCContext &context){
    context.setPdfStyle(m_previous);
}

ReplaceMidiAction::ReplaceMidiAction(const PCString &path, PCBytesPtr data) : m_path(path), m_data(std::move(data)){}

bool ReplaceMidiAction::execute(PCContext &context){
    const MidiState &current = context.getMidi();
    if(current.path == m_path && sameBytes(current.data, m_data)) return false;
    m_previous = current;
    MidiState midi;
    midi.path = m_path;
    midi.data = m_data;
    context.setMidi(midi);
    return true;
}

void ReplaceMidiAction::cancel(PCContext &context){
    context.setMidi(m_previous);
}

SetMidiSelectionAction::SetMidiSelectionAction(const MidiState &state)
    : m_tracks(state.tracks), m_from(state.from), m_to(state.to){}

bool SetMidiSelectionAction::execute(PCContext &context){
    const MidiState &current = context.getMidi();
    if(current.path.empty() || (current.tracks == m_tracks && current.from == m_from && current.to == m_to))
        return false;
    m_previous = current;
    MidiState next = current;
    next.tracks = m_tracks;
    next.from = m_from;
    next.to = m_to;
    next.configured = true;
    context.setMidi(next);
    return true;
}

void SetMidiSelectionAction::cancel(PCContext &context){
    context.setMidi(m_previous);
}

AddTextBlockAction::AddTextBlockAction(const PCString &text) : m_text(text){}

bool AddTextBlockAction::execute(PCContext &context){
    if(m_block){
        context.insertTextBlock(static_cast<int>(context.getAnalysis().texts.size()), *m_block);
        return true;
    }
    const int id = context.addTextBlock(m_text);
    m_block = AnalysisTextBlock{id, m_text};
    return true;
}

void AddTextBlockAction::cancel(PCContext &context){
    if(m_block) context.removeTextBlock(m_block->id);
}

AddTextToCanvasAction::AddTextToCanvasAction(const PCString &text, int index) : m_text(text), m_index(index){}

bool AddTextToCanvasAction::execute(PCContext &context){
    AnalysisItem item;
    item.type = AnalysisItem::Type::Text;
    if(m_block){
        context.insertTextBlock(static_cast<int>(context.getAnalysis().texts.size()), *m_block);
        item.refId = m_block->id;
    }
    else{
        const int id = context.addTextBlock(m_text);
        m_block = AnalysisTextBlock{id, m_text};
        item.refId = id;
        m_position = std::clamp(m_index, 0, static_cast<int>(context.getAnalysis().canvas.size()));
    }
    context.insertAnalysisItem(m_position, item);
    return true;
}

void AddTextToCanvasAction::cancel(PCContext &context){
    if(m_block) context.removeTextBlock(m_block->id);
}

DeleteTextBlockAction::DeleteTextBlockAction(int id) : m_id(id){}

bool DeleteTextBlockAction::execute(PCContext &context){
    const AnalysisState &state = context.getAnalysis();
    m_index = -1;
    for(size_t i = 0; i < state.texts.size(); ++i)
        if(state.texts[i].id == m_id){
            m_index = static_cast<int>(i);
            m_block = state.texts[i];
            break;
        }
    if(m_index < 0) return false;

    m_removedItems.clear();
    for(size_t i = 0; i < state.canvas.size(); ++i)
        if(state.canvas[i].type == AnalysisItem::Type::Text && state.canvas[i].refId == m_id)
            m_removedItems.emplace_back(static_cast<int>(i), state.canvas[i]);

    context.removeTextBlock(m_id);
    return true;
}

void DeleteTextBlockAction::cancel(PCContext &context){
    if(m_index < 0) return;
    context.insertTextBlock(m_index, m_block);
    for(const auto &removed : m_removedItems)
        context.insertAnalysisItem(removed.first, removed.second);
}

EditTextBlockAction::EditTextBlockAction(int id, const PCString &text) : m_id(id), m_text(text){}

bool EditTextBlockAction::execute(PCContext &context){
    const AnalysisTextBlock *block = context.findTextBlock(m_id);
    if(!block || block->text == m_text) return false;
    m_previous = block->text;
    context.setTextBlockText(m_id, m_text);
    return true;
}

void EditTextBlockAction::cancel(PCContext &context){
    context.setTextBlockText(m_id, m_previous);
}

PlaceAnalysisItemAction::PlaceAnalysisItemAction(const AnalysisItem &item, int index)
    : m_item(item), m_index(index){}

bool PlaceAnalysisItemAction::execute(PCContext &context){
    const bool exists = m_item.type == AnalysisItem::Type::Result
        ? context.findResult(m_item.refId) != nullptr
        : context.findTextBlock(m_item.refId) != nullptr;
    if(!exists) return false;
    m_position = std::clamp(m_index, 0, static_cast<int>(context.getAnalysis().canvas.size()));
    context.insertAnalysisItem(m_position, m_item);
    return true;
}

void PlaceAnalysisItemAction::cancel(PCContext &context){
    context.removeAnalysisItem(m_position);
}

RemoveAnalysisItemAction::RemoveAnalysisItemAction(int index) : m_index(index){}

bool RemoveAnalysisItemAction::execute(PCContext &context){
    const auto &canvas = context.getAnalysis().canvas;
    if(m_index < 0 || m_index >= static_cast<int>(canvas.size())) return false;
    m_item = canvas[static_cast<size_t>(m_index)];
    context.removeAnalysisItem(m_index);
    return true;
}

void RemoveAnalysisItemAction::cancel(PCContext &context){
    context.insertAnalysisItem(m_index, m_item);
}

MoveAnalysisItemAction::MoveAnalysisItemAction(int from, int to) : m_from(from), m_to(to){}

bool MoveAnalysisItemAction::execute(PCContext &context){
    const int size = static_cast<int>(context.getAnalysis().canvas.size());
    if(m_from == m_to || m_from < 0 || m_from >= size || m_to < 0 || m_to >= size) return false;
    context.moveAnalysisItem(m_from, m_to);
    return true;
}

void MoveAnalysisItemAction::cancel(PCContext &context){
    context.moveAnalysisItem(m_to, m_from);
}
