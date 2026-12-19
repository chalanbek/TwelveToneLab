#include "PCContext.h"

#include <algorithm>

namespace {
constexpr const char *kSubsetSizeError = "Подмножество должно быть меньше текущего множества";
constexpr const char *kSupsetSizeError = "Надмножество должно быть больше текущего множества";

PCString forteFieldText(const PCSet &set){
    return set.size() == 0 ? PCString() : set.getForteNumber();
}

PCString setsToText(const std::vector<PCSet> &sets){
    PCString result;
    for(size_t i = 0; i < sets.size(); ++i){
        if(i != 0) result += '\n';
        result += sets[i].getNormalForm().toString();
    }
    return result;
}
}

void PCContext::processUserSetInput(const PCString &input){
    PCPitches pcs = PCCalc::pitchesByString(input);
    m_set = pcs;
    m_set.adjustNumberBySet();
    m_userSetInput = pcs.toString();
    m_userForteNumberInput = forteFieldText(m_set);
    recalculateContext();
}

void PCContext::processUserNumberInput(const PCString &input){
    if(!PCCalc::PCValNum(input)) return;
    const int idx = PCCalc::forteTable[input];
    if(idx < 0) return;
    m_userForteNumberInput = PCCalc::processFNumString(input);
    if(idx == m_set.getForteTableIdx()) return;
    m_set.adjustSetByNumber(m_userForteNumberInput);
    m_userSetInput = m_set.getPrimeForm().toString();
    recalculateContext();
}

void PCContext::processUserCheckBoxesInput(const PCVector &input){
    clear();
    m_set.clear();
    for(auto it : input) m_set.addPc(it);
    m_set.adjustNumberBySet();
    m_userSetInput = m_set.getNormalForm().toString();
    m_userForteNumberInput = forteFieldText(m_set);
    recalculateContext();
}

void PCContext::setMatrixType(PCCalc::MatrixType type){
    m_matrixType = type;
    calculateMatrix();
}

void PCContext::setSubSetsType(PCCalc::SetType type){
    m_subsetsType = type;
    calculateRelatedSets();
}

void PCContext::setSupSetsType(PCCalc::SetType type){
    m_supsetsType = type;
    calculateRelatedSets();
}

const PCString &PCContext::getUserForteNuberInput() const {return m_userForteNumberInput;}
const PCString &PCContext::getUserSetInput() const {return m_userSetInput;}
const PCMatrix &PCContext::getMatrix() const{return  m_matrix;}
PCCalc::MatrixType PCContext::getMatrixType() const{return m_matrixType;}
PCCalc::SetType PCContext::getSubSetsType() const{return m_subsetsType;}
PCCalc::SetType PCContext::getSupSetsType() const{return m_supsetsType;}
const std::vector<PCSet> &PCContext::getSubSets() const{return m_subsets;}
const std::vector<PCSet> &PCContext::getSupSets() const{return m_supsets;}
const PCString &PCContext::getSubSetsText() const{return m_subsetsText;}
const PCString &PCContext::getSupSetsText() const{return m_supsetsText;}
PCPitches PCContext::getNormalForm() const{return m_set.getNormalForm();}
ICVector PCContext::getIcVector() const{return m_set.fillICVector();}

PCString PCContext::getZMateNumber() const{
    const int idx = m_set.getForteTableIdx();
    if(idx < 0) return PCString();
    return PCCalc::forteTable[idx].getZMateNumber();
}

void PCContext::applyZMate(){
    const PCString mate = getZMateNumber();
    if(mate.empty()) return;
    const int shift = m_set.getTn();
    const bool inverted = m_set.isInverted();
    processUserNumberInput(mate);
    if(inverted) m_set.TI();
    m_set.Tn(shift);
    syncWithSet();
}

bool PCContext::contains(int pc) const{return m_set.contains(pc);}

void PCContext::addPc(int pc){
    m_set.addPc(pc);
    syncWithSet();
}

void PCContext::removePc(int pc){
    m_set.removePc(pc);
    syncWithSet();
}

void PCContext::transpose(int n){
    m_set.Tn(n);
    syncWithSet();
}

void PCContext::invert(){
    m_set.TI();
    syncWithSet();
}

void PCContext::syncWithSet(){
    m_set.adjustNumberBySet();
    m_userSetInput = m_set.getNormalForm().toString();
    m_userForteNumberInput = forteFieldText(m_set);
    recalculateContext();
}

void PCContext::fillSetForms(){
    m_primeForm = m_set.getPrimeForm();
    m_normalForm = m_set.getNormalForm();
}

void PCContext::calculateMatrix(){
    m_matrix = m_set.calculateMatrix(m_matrixType);
}

void PCContext::calculateRelatedSets(){
    m_subsets.clear();
    m_supsets.clear();
    m_subsetsText.clear();
    m_supsetsText.clear();

    const int size = static_cast<int>(m_set.size());
    if(size == 0) return;

    if(m_subsetsType != PCCalc::PCstUNDEFINED){
        const int n = static_cast<int>(m_subsetsType);
        if(n > size) m_subsetsText = kSubsetSizeError;
        else{
            m_subsets = m_set.subSets(static_cast<size_t>(n));
            m_subsetsText = setsToText(m_subsets);
        }
    }

    if(m_supsetsType != PCCalc::PCstUNDEFINED){
        const int n = static_cast<int>(m_supsetsType);
        if(n < size) m_supsetsText = kSupsetSizeError;
        else{
            m_supsets = m_set.supSets(static_cast<size_t>(n));
            m_supsetsText = setsToText(m_supsets);
        }
    }
}

void PCContext::clear(){
    m_primeForm.clear();
    m_normalForm.clear();
    m_matrix.clear();
    m_userSetInput.clear();
    m_userForteNumberInput.clear();
}

void PCContext::recalculateContext(){
    fillSetForms();
    calculateMatrix();
    calculateRelatedSets();
}

const PCResult *PCContext::addResult(){
    if(!PCCalc::checkSetSize(static_cast<int>(m_set.size()))) return nullptr;
    m_results.emplace_back(m_set);
    m_results.back().setId(m_nextResultId++);
    return &m_results.back();
}

void PCContext::insertResult(int index, const PCResult &result){
    if(index < 0 || index > static_cast<int>(m_results.size())) return;
    m_results.insert(m_results.begin() + index, result);
    if(result.getId() >= m_nextResultId) m_nextResultId = result.getId() + 1;
}

void PCContext::removeResult(int index){
    if(index < 0 || index >= static_cast<int>(m_results.size())) return;
    m_results.erase(m_results.begin() + index);
}

void PCContext::moveResult(int from, int to){
    const int size = static_cast<int>(m_results.size());
    if(from < 0 || from >= size || to < 0 || to >= size || from == to) return;
    const PCResult moved = m_results[static_cast<size_t>(from)];
    m_results.erase(m_results.begin() + from);
    m_results.insert(m_results.begin() + to, moved);
}

void PCContext::setResultDescription(int index, const PCString &description){
    if(index < 0 || index >= static_cast<int>(m_results.size())) return;
    m_results[static_cast<size_t>(index)].setDescription(description);
}

const std::vector<PCResult> &PCContext::getResults() const{
    return m_results;
}

void PCContext::setName(const PCString &name){ m_name = name; }
const PCString &PCContext::getName() const{ return m_name; }
void PCContext::setPath(const PCString &path){ m_path = path; }
const PCString &PCContext::getPath() const{ return m_path; }
bool PCContext::hasPath() const{ return !m_path.empty(); }
void PCContext::setModified(bool modified){ m_modified = modified; }
bool PCContext::isModified() const{ return m_modified; }

const PdfState &PCContext::getPdf() const{ return m_pdf; }
void PCContext::setPdf(const PdfState &pdf){ m_pdf = pdf; }
void PCContext::addPdfMark(const PdfMark &mark){ m_pdf.marks.push_back(mark); }
void PCContext::removeLastPdfMark(){ if(!m_pdf.marks.empty()) m_pdf.marks.pop_back(); }
const PdfStyle &PCContext::getPdfStyle() const{ return m_pdfStyle; }
void PCContext::setPdfStyle(const PdfStyle &style){ m_pdfStyle = style; }
const MidiState &PCContext::getMidi() const{ return m_midi; }
void PCContext::setMidi(const MidiState &midi){ m_midi = midi; }

const AnalysisState &PCContext::getAnalysis() const{ return m_analysis; }

PCSnapshot PCContext::snapshot() const{
    PCSnapshot result;
    for(int pc : m_set) result.set.push_back(pc);
    result.userSetInput = m_userSetInput;
    result.userForteNumberInput = m_userForteNumberInput;
    result.matrixType = m_matrixType;
    result.subsetsType = m_subsetsType;
    result.supsetsType = m_supsetsType;
    for(const PCResult &item : m_results){
        PCResultRecord record;
        record.id = item.getId();
        const PCPitches normal = item.getSet().getNormalForm();
        for(int pc : normal) record.pcs.push_back(pc);
        record.description = item.getDesription();
        result.results.push_back(std::move(record));
    }
    result.nextResultId = m_nextResultId;
    result.pdf = m_pdf;
    result.pdfStyle = m_pdfStyle;
    result.midi = m_midi;
    result.analysis = m_analysis;
    return result;
}

void PCContext::restore(const PCSnapshot &snapshot){
    m_set.clear();
    for(int pc : snapshot.set) m_set.addPc(pc);
    m_set.adjustNumberBySet();
    m_userSetInput = snapshot.userSetInput;
    m_userForteNumberInput = snapshot.userForteNumberInput;
    m_matrixType = snapshot.matrixType;
    m_subsetsType = snapshot.subsetsType;
    m_supsetsType = snapshot.supsetsType;
    recalculateContext();

    m_results.clear();
    int nextId = std::max(snapshot.nextResultId, 1);
    for(const PCResultRecord &record : snapshot.results){
        const PCPitches pitches(record.pcs);
        PCSet set(pitches);
        if(!PCCalc::checkSetSize(static_cast<int>(set.size()))) continue;
        set.adjustNumberBySet();
        PCResult item(set, record.description);
        item.setId(record.id);
        m_results.push_back(item);
        nextId = std::max(nextId, record.id + 1);
    }
    m_nextResultId = nextId;

    m_pdf = snapshot.pdf;
    m_pdfStyle = snapshot.pdfStyle;
    m_midi = snapshot.midi;
    m_analysis = snapshot.analysis;
}

const PCResult *PCContext::findResult(int id) const{
    for(const PCResult &result : m_results)
        if(result.getId() == id) return &result;
    return nullptr;
}

const AnalysisTextBlock *PCContext::findTextBlock(int id) const{
    for(const AnalysisTextBlock &block : m_analysis.texts)
        if(block.id == id) return &block;
    return nullptr;
}

int PCContext::addTextBlock(const PCString &text){
    const int id = m_analysis.nextTextId++;
    m_analysis.texts.push_back(AnalysisTextBlock{id, text});
    return id;
}

void PCContext::insertTextBlock(int index, const AnalysisTextBlock &block){
    index = std::clamp(index, 0, static_cast<int>(m_analysis.texts.size()));
    m_analysis.texts.insert(m_analysis.texts.begin() + index, block);
    if(block.id >= m_analysis.nextTextId) m_analysis.nextTextId = block.id + 1;
}

void PCContext::removeTextBlock(int id){
    auto &texts = m_analysis.texts;
    texts.erase(std::remove_if(texts.begin(), texts.end(),
                               [id](const AnalysisTextBlock &block){ return block.id == id; }),
                texts.end());
    auto &canvas = m_analysis.canvas;
    canvas.erase(std::remove_if(canvas.begin(), canvas.end(),
                                [id](const AnalysisItem &item){
                                    return item.type == AnalysisItem::Type::Text && item.refId == id;
                                }),
                 canvas.end());
}

void PCContext::setTextBlockText(int id, const PCString &text){
    for(AnalysisTextBlock &block : m_analysis.texts)
        if(block.id == id){
            block.text = text;
            return;
        }
}

void PCContext::insertAnalysisItem(int index, const AnalysisItem &item){
    index = std::clamp(index, 0, static_cast<int>(m_analysis.canvas.size()));
    m_analysis.canvas.insert(m_analysis.canvas.begin() + index, item);
}

void PCContext::removeAnalysisItem(int index){
    if(index < 0 || index >= static_cast<int>(m_analysis.canvas.size())) return;
    m_analysis.canvas.erase(m_analysis.canvas.begin() + index);
}

void PCContext::moveAnalysisItem(int from, int to){
    const int size = static_cast<int>(m_analysis.canvas.size());
    if(from < 0 || from >= size || to < 0 || to >= size || from == to) return;
    const AnalysisItem moved = m_analysis.canvas[static_cast<size_t>(from)];
    m_analysis.canvas.erase(m_analysis.canvas.begin() + from);
    m_analysis.canvas.insert(m_analysis.canvas.begin() + to, moved);
}
