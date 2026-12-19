#include "PCResult.h"

PCResult::PCResult(const PCSet &set, const PCString &description) : m_set(set), m_description(description){
    m_set.fillICVector(m_vector);
    formStrings();
}

void PCResult::changeSet(const PCSet &set){
    m_set = set;
    m_set.fillICVector(m_vector);
    formStrings();
}

void PCResult::setDescription(const PCString &description){m_description = description;}

const PCString &PCResult::getForteNumber() const {return m_forteNumberString;}
const PCString &PCResult::getNormalForm() const {return m_normalFormString;}
const PCString &PCResult::getPrimeForm() const {return m_primeFormString;}
const PCString &PCResult::getVector() const {return m_vectorString;}
const PCString &PCResult::getDesription() const {return m_description;}
int PCResult::getId() const {return m_id;}
const PCSet &PCResult::getSet() const {return m_set;}
void PCResult::setId(int id){m_id = id;}

void PCResult::formStrings(){
    m_forteNumberString = m_set.getForteNumber();
    m_normalFormString = m_set.getNormalForm().toString();
    m_primeFormString = m_set.getPrimeForm().toString();
    m_vectorString.clear();
    m_vectorString += '<';
    for(size_t i=0; i < IC_VEC_SIZE; ++i){
        m_vectorString += std::to_string(m_vector[i]);
        if(i != IC_VEC_SIZE - 1) m_vectorString += ", ";
    }
    m_vectorString += ">";
}