#include "PCContext.h"

namespace {
PCString forteFieldText(const PCSet &set){
    return set.size() == 0 ? PCString() : set.getForteNumber();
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
}

void PCContext::setSupSetsType(PCCalc::SetType type){
    m_supsetsType = type;
}

const PCString &PCContext::getUserForteNuberInput() const {return m_userForteNumberInput;}
const PCString &PCContext::getUserSetInput() const {return m_userSetInput;}
const PCMatrix &PCContext::getMatrix() const{return  m_matrix;}
const PCSet &PCContext::getSet() const{return m_set;}

void PCContext::fillSetForms(){
    m_primeForm = m_set.getPrimeForm();
    m_normalForm = m_set.getNormalForm();
}

void PCContext::calculateMatrix(){
    m_matrix = m_set.calculateMatrix(m_matrixType);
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
}

const PCResult *PCContext::addResult(){
    if(!PCCalc::checkSetSize(static_cast<int>(m_set.size()))) return nullptr;
    m_results.emplace_back(m_set);
    return &m_results.back();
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