#include "PCSetClass.h"
#include "ForteTable.h"

PCSetClass::PCSetClass(const PCPitches& pitches, const PCString& forteNumber, const PCString& zMateNumber)
    :m_pcs(pitches), m_forteNumber(forteNumber), m_zMateNumber(zMateNumber){}

PCPitches PCSetClass::Tn(int n) const{
    PCPitches result = m_pcs;
    result.Tn(n);
    return result;
}

PCPitches PCSetClass::invert() const{
    PCPitches result = m_pcs;
    result.invert();
    return result;
}

const PCString &PCSetClass::getForteNumber() const{return m_forteNumber;}

const PCString &PCSetClass::getZMateNumber() const{return m_zMateNumber;}

bool PCSetClass::compByTn(const PCPitches &other) const{
    return m_pcs.compByTn(other);
}

bool PCSetClass::compByIn(const PCPitches &other) const{
    return m_pcs.compByIn(other);
}

bool PCSetClass::operator==(const PCSetClass& other) const{
    return (m_pcs == other.m_pcs);
}

bool PCSetClass::operator==(const PCSet& other) const{
    PCPitches tmp = other.getPrimeForm();
    return(m_pcs == tmp);
}

bool PCSetClass::operator==(const PCInitList& other) const{
    PCPitches tmp(other);
    tmp.primalise();
    return (m_pcs == tmp);
}

bool PCSetClass::operator==(const PCPitches& other) const{
    PCPitches tmp = other.primalise();
    return (m_pcs == tmp);
}

bool PCSetClass::operator!=(const PCSetClass& other) const{
    return !(*this == other);
}

bool PCSetClass::operator!=(const PCSet& other) const{
    return !(*this == other);
}

bool PCSetClass::operator!=(const PCInitList& other) const{
    return !(*this == other);
}

bool PCSetClass::operator!=(const PCPitches& other) const{
    return !(*this == other);
}

std::ostream& operator<<(std::ostream& os, const PCSetClass& setClass){
    os << setClass.m_pcs;
    return os;
}