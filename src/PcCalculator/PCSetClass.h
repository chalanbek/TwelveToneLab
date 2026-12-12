#pragma once
#include "PCDefines.h"
#include "PCPitches.h"
#include "PCSet.h"

namespace PCCalc{
    class ForteTable;
}

/**
 * @brief A set class containing the collection of pitch-class sets of its prime form, its Forte number, and the Forte number of its Z-related set (if one exists).
 * It serves as a key unit for conducting analysis and generating results.
 */
struct PCSetClass{
public:
    using iterator = typename PCPitches::iterator;
    using const_iterator = typename PCPitches::const_iterator;
    iterator begin() {return m_pcs.begin();}
    iterator end() {return m_pcs.end();}
    const_iterator begin() const {return m_pcs.begin();}
    const_iterator end() const {return m_pcs.end();}


    PCSetClass() = delete;
    /**
     * @brief Construct a new PCSetClass object
     * @param pitches collection of pitch classes in it's prime form
     * @param forteNumber Forte number as string
     * @param zMateNumber Forte number of z-mate as string (empty if doesnt't exist)
     */
    PCSetClass(const PCPitches& pitches, const PCString& forteNumber, const PCString& zMateNumber = "");

    /**
     * @brief Returns a collection of pitch classes transposed by the provided value. 
     * Does not modify the state of the object.
     * @param n Transposition value
     * @return Transposed collection of pitch classes.
     */
    PCPitches Tn(int n) const;

    /**
     * @brief Returns an inverted collection of pitch classes.
     * Does not modify the state of the object.
     * @return Inverted collection of pitch classes.
     */
    PCPitches invert() const;

    /**
     * @brief Get the Forte Number const reference
     * @return const PCString& 
     */
    const PCString &getForteNumber() const;
    
    /**
     * @brief Get the z-mate Forte Number const reference
     * @return const PCString& 
     */
    const PCString &getZMateNumber() const;

    /**
     * @brief Checks whether a collection of a given set class can be obtained from a provided collection of pitch classes by means of transposition.
     * 
     * @param other Collection of pich classes
     * @return true 
     * @return false 
     */
    bool compByTn(const PCPitches &other) const;

    /**
     * @brief Checks whether a collection of a given set class can be obtained from a provided collection of pitch classes by means of inversion followed by transposition.
     * 
     * @param other Collection of pitch classes
     * @return true 
     * @return false 
     */
    bool compByIn(const PCPitches &other) const;

    bool operator==(const PCSetClass& other) const;
    bool operator==(const PCSet& other) const;
    bool operator==(const PCInitList& other) const;
    bool operator==(const PCPitches& other) const;
    bool operator!=(const PCSetClass& other) const;
    bool operator!=(const PCSet& other) const;
    bool operator!=(const PCInitList& other) const;
    bool operator!=(const PCPitches& other) const;
    friend std::ostream& operator<<(std::ostream& os, const PCSetClass& setClass);

private:
    friend class PCCalc::ForteTable;
    PCPitches m_pcs;        ///< collection of pitch classes
    PCString m_forteNumber; ///< Forte number of set class
    PCString m_zMateNumber; ///< Forte number of z-mate of set class
};