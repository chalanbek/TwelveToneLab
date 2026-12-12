#pragma once
#include "PCSet.h"
#include "PCDefines.h"

class PCResult{
public:
    PCResult() = delete;
    PCResult(const PCSet &set, const PCString &description = PCString());
    void changeSet(const PCSet &set);
    void setDescription(const PCString &description);

    const PCString &getNormalForm() const;
    const PCString &getPrimeForm() const;
    const PCString &getVector() const;
    const PCString &getDesription() const;
private:
    void formStrings();
    PCSet m_set;
    ICVector m_vector;
    PCString m_normalFormString;
    PCString m_primeFormString;
    PCString m_vectorString;
    PCString m_description;
};