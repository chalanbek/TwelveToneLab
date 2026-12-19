#include <algorithm>
#include "PCSet.h"
#include "ForteTable.h"

PCSet::PCSet(const PCString &numberI){
    m_forteTableIdx = PCCalc::forteTable[numberI];
    if(m_forteTableIdx < 0) return;
    m_pcs = PCCalc::forteTable[m_forteTableIdx];
}

PCSet::PCSet(const PCInitList &pcsI)
    :m_pcs(pcsI){}

void PCSet::addPc(int pc){
    m_pcs.addPc(pc);
    unverifie();
}

PCSet::PCSet(const PCPitches &pcsI)
    :m_pcs(pcsI){}


void PCSet::addPc(const PCInitList &pcv){
    m_pcs.addPc(pcv);
    unverifie();
}

void PCSet::addPc(const PCPitches &pcv){
    m_pcs.addPc(pcv);
    unverifie();
}

void PCSet::addPc(const PCSet &pcv){
    m_pcs.addPc(pcv.m_pcs);
    unverifie();
}

void PCSet::removePc(int pc){
    m_pcs.removePc(pc);
    unverifie();
}

void PCSet::removePc(const PCInitList &pcv){
    m_pcs.removePc(pcv);
    unverifie();
}


const PCMatrix &PCSet::calculateMatrix(PCCalc::MatrixType type){
    m_matrix.setType(type);
    return m_matrix.calculate(m_pcs);
}

PCSet &PCSet::Tn(int n){
    n = PCCalc::pcNNorm(n);
    m_pcs.Tn(n);
    m_T = (m_T+n)%12;
    return *this;
}

PCSet &PCSet::setTn(int n){
    n = PCCalc::pcNNorm(n-m_T);
    return Tn(n);
}

PCSet &PCSet::TI(){
    m_pcs.invert();
    m_I = !m_I;
    m_T = PCCalc::pcNNorm(m_T*-1);
    return *this;
}

PCSet &PCSet::TI(int n){
    TI();
    Tn(n);
    return *this;
}

ICVector PCSet::fillICVector() const{
    ICVector icv;
    return fillICVector(icv);
}


ICVector &PCSet::fillICVector(ICVector &icv) const{
    for(int i=0; i < 6; ++i)
        icv[i] = 0;

    if(size() <= 1) return icv;
    
    for(size_t i=0; i < m_pcs.size()-1; ++i)
        for(size_t j=i+1; j < m_pcs.size(); ++j){
            int dif = m_pcs[i]-m_pcs[j];
            if(!dif) continue;
            dif = PCCalc::pcNNorm(dif);
            dif = (dif < 12-dif) ? dif : 12-dif;
            ++icv[dif-1];
        }
    return icv;
}

PCPitches PCSet::getPrimeForm() const{
    PCPitches result = m_pcs;
    return result.primalise();
}

PCPitches PCSet::getNormalForm() const{
    PCPitches result = m_pcs;
    return result.normalize();
}

PCString PCSet::getForteNumber() const{
    return PCCalc::forteTable[m_forteTableIdx].getForteNumber();
}

int PCSet::adjustSetByNumber(const PCString &number){
    int idx = PCCalc::forteTable[number];
    if(idx < 0) return idx;
    *this = PCCalc::forteTable[idx];
    return 0;
}

int PCSet::adjustNumberBySet(){
    if(!PCCalc::checkSetSize(size())) return PCCalc::PC_WRONG_SET_SIZE;
    int idx = PCCalc::forteTable.idxBySet(m_pcs);
    if(idx < 0) return idx;

    int tmpT{0};
    bool tmpI{false};
    
    PCPitches scPcs;
    scPcs = PCCalc::forteTable[idx];
    if(scPcs.compByIn(m_pcs)){
        scPcs.invert();
        tmpI = true;
    }
    else{
        if(!scPcs.compByTn(m_pcs)) return m_forteTableIdx = PCCalc::PC_INVALID_SET;
    }
    
    for(int i=0; i < 12; ++i){
        if(scPcs == m_pcs){
            tmpT = i;
            break;
        }
        scPcs.Tn(1);
    }

    m_T = tmpT;
    m_I = tmpI;
    return m_forteTableIdx = idx;
}

size_t PCSet::size() const{
    return m_pcs.size();
}

bool PCSet::contains(int pc) const{
    return m_pcs.contains(pc);
}

std::vector<PCSet> PCSet::subSets(size_t n)const{
    std::vector<PCSet> result;
    if(!(n >= 3 && n <= 9) || n > size()) return result;

    std::vector<bool> mask(size(), false);
    for (size_t i = 0; i < n; ++i) mask[i] = true;

    do {
        PCVector subset;
        for (size_t i = 0; i < size(); ++i)
            if (mask[i]) subset.push_back(m_pcs[i]);
        result.emplace_back(subset);
    } while (std::prev_permutation(mask.begin(), mask.end()));

    return result;
}

std::vector<PCSet> PCSet::supSets(size_t n)const{
    std::vector<PCSet> result;
    if(!(n >= 3 && n <= 9) || n < size()) return result;
    if(n == size()) {
        result.push_back(*this);
        return result;
    }

    PCSet left = PCPitches::filledPCPitches();
    for(auto it : *this)
        left.removePc(it);

    size_t need = n - size();

    std::vector<bool> mask(left.size(), false);
    for (size_t i = 0; i < need; ++i) mask[i] = true;

    do {
        PCSet supset = *this;
        for (size_t i = 0; i < left.size(); ++i)
            if (mask[i]) supset.addPc(left.m_pcs[i]);
        result.push_back(supset);
    } while (std::prev_permutation(mask.begin(), mask.end()));

    return result;
}

PCSet& PCSet::operator=(const PCSetClass& other){
    m_pcs = other;
    unverifie();
    m_forteTableIdx = PCCalc::forteTable.idxBySet(other);
    return *this;
}

PCSet& PCSet::operator=(const PCPitches& other){
    m_pcs = other;
    unverifie();
    return *this;
}

PCSet& PCSet::operator=(const PCInitList& other){
    m_pcs = other;
    unverifie();
    return *this;
}

bool PCSet::operator==(const PCSet &other) const{
    return (m_pcs == other.m_pcs);
}

bool PCSet::operator==(const PCPitches &other) const{
    return (m_pcs == other);
}

bool PCSet::operator==(const PCInitList &other) const{
    return (m_pcs == other);
}

bool PCSet::operator!=(const PCSet &other) const{
    return !(*this == other);
}

bool PCSet::operator!=(const PCPitches &other) const{
    return !(*this == other);
}

bool PCSet::operator!=(const PCInitList &other) const{
    return !(*this == other);
}

PCSet PCSet::operator+(const PCSet &other) const{
    PCSet result = *this;
    result.addPc(other);
    return result;
}

PCSet PCSet::operator+(const PCPitches &other) const{
    PCSet result = *this;
    result.addPc(other);
    return result;
}

PCSet PCSet::operator+(const PCInitList &other) const{
    PCSet result = *this;
    result.addPc(other);
    return result;
}


PCSet& PCSet::operator+=(const PCSet &other){
    return *this = (*this + other);
}

PCSet& PCSet::operator+=(const PCPitches &other){
    return *this = (*this + other);
}

PCSet& PCSet::operator+=(const PCInitList &other){
    return *this = (*this + other);
}

std::ostream& operator<<(std::ostream &os, const PCSet &set){
    os<<set.m_pcs;
    return os;
}


int PCSet::getForteTableIdx() const{
    return m_forteTableIdx;
}

int PCSet::getTn() const{
    return m_T;
}

bool PCSet::isInverted() const{
    return m_I;
}

void PCSet::unverifie(){
    m_T = 0;
    m_I = false;
    m_forteTableIdx = PCCalc::PC_UNVERIFIED;
}

void PCSet::clear(){
    m_pcs.clear();
    unverifie();
}
