#include "PCContext.h"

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
const std::vector<PCSet> &PCContext::getSubSets() const{return m_subsets;}
const std::vector<PCSet> &PCContext::getSupSets() const{return m_supsets;}
const PCString &PCContext::getSubSetsText() const{return m_subsetsText;}
const PCString &PCContext::getSupSetsText() const{return m_supsetsText;}
PCPitches PCContext::getNormalForm() const{return m_set.getNormalForm();}
ICVector PCContext::getIcVector() const{return m_set.fillICVector();}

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
    return &m_results.back();
}

void PCContext::insertResult(int index, const PCResult &result){
    if(index < 0 || index > static_cast<int>(m_results.size())) return;
    m_results.insert(m_results.begin() + index, result);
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
