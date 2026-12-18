#include "PCAction.h"
#include "PCContext.h"

namespace {
bool validIndex(const PCContext &context, int index){
    return index >= 0 && index < static_cast<int>(context.getResults().size());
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

void ClearSetAction::apply(PCContext &context){ context.processUserSetInput(PCString()); }

bool RecordResultAction::execute(PCContext &context){
    return context.addResult() != nullptr;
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

ReplacePdfAction::ReplacePdfAction(const PCString &path) : m_path(path){}

bool ReplacePdfAction::execute(PCContext &context){
    if(context.getPdf().path == m_path) return false;
    m_previous = context.getPdf();
    context.setPdf(PdfState{m_path, {}});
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

ReplaceMidiAction::ReplaceMidiAction(const PCString &path) : m_path(path){}

bool ReplaceMidiAction::execute(PCContext &context){
    if(context.getMidi().path == m_path) return false;
    m_previous = context.getMidi();
    MidiState midi;
    midi.path = m_path;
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
