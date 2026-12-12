#include "PCPitches.h"
#include <iostream>
#include <algorithm>
#include "PCSetClass.h"

PCPitches::PCPitches(const PCInitList &pitches){
    for(auto it : pitches)
        addPc(it);
}

PCPitches::PCPitches(const PCVector &pitches){
    for(auto it : pitches)
        addPc(it);
}

size_t PCPitches::size() const{
    return m_pcs.size();
}

PCString PCPitches::toString() const{
    return toStringCommon(m_pcs, false);
}

PCString PCPitches::toCompactString() const{
    return toStringCommon(m_pcs, true);
}

PCString PCPitches::toStringCommon(const PCPitches &pcs, bool compact){
    PCString result;
    for(size_t i=0; i < pcs.size(); ++i){
        PCString s;
        if(pcs[i] == 10) s = "t";
        else
        if(pcs[i] == 11) s = "e";
        else s = std::to_string(pcs[i]);
        result += s;
        if(!compact)
            if(i < pcs.size()-1) result += ' ';
    }
    return result;
}

int PCPitches::compareCompactness(const PCVector &a, size_t sa,
                                  const PCVector &b, size_t sb){
    if(a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    const size_t n = a.size();
    for(size_t k = 1; k < n; ++k){
        int ca = PCCalc::pcNNorm(a[(sa + n - k) % n] - a[sa]);
        int cb = PCCalc::pcNNorm(b[(sb + n - k) % n] - b[sb]);
        if(ca != cb) return ca < cb ? -1 : 1;
    }
    return 0;
}

int PCPitches::compareCompactness(const PCVector &a, const PCVector &b){
    return compareCompactness(a, 0, b, 0);
}

PCPitches &PCPitches::normalize(){
    const size_t size = m_pcs.size();
    if(size <= 1) return *this;

    std::sort(m_pcs.begin(), m_pcs.end());

    size_t best = 0;
    for(size_t s = 1; s < size; ++s){
        int cmp = compareCompactness(m_pcs, s, m_pcs, best);
        if(cmp < 0 || (cmp == 0 && m_pcs[s] < m_pcs[best])) best = s;
    }

    std::rotate(begin(),
                m_pcs.begin() + static_cast<std::ptrdiff_t>(best),
                m_pcs.end());
    return *this;
}

PCPitches PCPitches::normalize() const{
    PCPitches result = *this;
    result.normalize();
    return result;
}

PCPitches &PCPitches::invert(){
    for(auto &it : *this)
        it = PCCalc::pcNNorm(0-it);
    return *this;
}

PCPitches PCPitches::invert() const{
    PCPitches result = *this;
    result.invert();
    return result;
}


PCPitches &PCPitches::primalise(){
    if(m_pcs.empty()) return *this;

    normalize();

    PCPitches inv(*this);
    inv.invert();
    inv.normalize();

    if(compareCompactness(inv.m_pcs, m_pcs) < 0)
        m_pcs.swap(inv.m_pcs);

    Tn(-m_pcs[0]);
    return *this;
}

PCPitches PCPitches::primalise() const{
    PCPitches result = *this;
    result.primalise();
    return result;
}

bool PCPitches::contains(int pc) const{
    if(!PCCalc::checkPcVal(pc)) return false;
    return !(std::find(m_pcs.begin(), m_pcs.end(), pc) == m_pcs.end());
}

void PCPitches::addPc(int pc){
    if(!PCCalc::checkPcVal(pc)) return;
    if(std::find(begin(), end(), pc) == end()) m_pcs.push_back(pc);
}

void PCPitches::addPc(const PCInitList &pcv){
    for(auto it : pcv) addPc(it); 
}

void PCPitches::addPc(const PCPitches &pcv){
    for(auto it : pcv) addPc(it);
}

void PCPitches::addPc(const PCVector &pcv){
    for(auto it : pcv) addPc(it);
}

void PCPitches::removePc(int pc){
    if(!PCCalc::checkPcVal(pc)) return;
    m_pcs.erase(std::remove(m_pcs.begin(), m_pcs.end(), pc), m_pcs.end());
}

void PCPitches::removePc(const PCInitList &pcv){
    for(auto it : pcv) removePc(it);
}

void PCPitches::Tn(int n){
    n = PCCalc::pcNNorm(n);
    for(auto &it : m_pcs) it = (it+n)%12;
}

void PCPitches::clear(){
    m_pcs.clear();
}

bool PCPitches::compByTn(const PCPitches &other) const{
    if(size() != other.size()) return false;
    if(size() <= 1) return true;
    PCPitches v1 = *this;
    PCPitches v2 = other;
    v1.normalize();
    v1.Tn(v1[0]*-1);
    v2.normalize();
    v2.Tn(v2[0]*-1);
    return (v1 == v2);
}

bool PCPitches::compByIn(const PCPitches &other) const{
    return compByTn(other.invert());
}

PCPitches PCPitches::filledPCPitches(){
    PCPitches res;
    for(int i=0; i < 12; ++i) res.addPc(i);
    return res;
}

bool PCPitches::operator==(const PCPitches& other) const{
    if(this == &other) return true;
    if (m_pcs.size() != other.m_pcs.size())
        return false;

    PCPitches lhs(*this);
    PCPitches rhs(other);
    lhs.normalize();
    rhs.normalize();

    for (size_t i = 0; i < lhs.size(); ++i)
        if (lhs.m_pcs[i] != rhs.m_pcs[i])
            return false;
    return true;
}

bool PCPitches::operator==(const PCInitList& other) const{
    return *this == PCPitches(other);
}


bool PCPitches::operator!=(const PCPitches& other) const{
    return !(*this == other);
}

bool PCPitches::operator!=(const PCInitList& other) const{
    return !(*this == other);
}

PCPitches& PCPitches::operator=(const PCSetClass& other){
    m_pcs.clear();
    for(auto it : other) addPc(it);
    return *this;
}

PCPitches& PCPitches::operator=(const PCVector& other){
    m_pcs.clear();
    addPc(other);
    return *this;
}

PCPitches& PCPitches::operator=(const PCInitList& other){
    m_pcs.clear();
    addPc(other);
    return *this;
}

PCPitches PCPitches::operator+(const PCInitList& other) const{
    PCPitches result;
    result.addPc(m_pcs);
    result.addPc(other);
    return result;
}

PCPitches PCPitches::operator+(const PCPitches& other) const{
    PCPitches result;
    result.addPc(m_pcs);
    result.addPc(other);
    return result;
}


int PCPitches::operator[](int idx) const{
    return m_pcs[idx];
}

std::ostream& operator<<(std::ostream& os, const PCPitches& pitches){
    os << "{"<< pitches.toString() << "}";
    return os;
}