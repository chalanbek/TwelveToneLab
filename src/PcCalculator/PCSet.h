#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <iterator>

#include "PCDefines.h"
#include "PCPitches.h"
#include "PCMatrix.h"

/**
 * @brief Set of pitch classes. Operates with a collection of pitch classes, its transposition and inversion.
 * Introduces basic interfaces for working widgets with a collection of pitch classes.
 */
class PCSet{
public:
    using iterator = typename PCPitches::iterator;
    using const_iterator = typename PCPitches::const_iterator;

    iterator begin() {return m_pcs.begin();}
    iterator end() {return m_pcs.end();}
    const_iterator begin() const {return m_pcs.begin();}
    const_iterator end() const {return m_pcs.end();}

    PCSet() = default;
    /**
     * @brief Construct a new Set of pitch classes and filling it with the contents of the prime form of its set class.
     * @param numberI Forte number.
     */
    PCSet(const PCString &numberI);

    /**
     * @brief Construct a new Set of pitch classes and filling it with the contents of std::initializer_list modulo 12([0;11]).
     * @param pcsI a collection of pitch classes.
     */
    PCSet(const PCInitList &pcsI);

    /**
     * @brief Construct a new Set of pitch classes and filling it with the contents of a collection of pitch classes modulo 12([0;11]).
     * @param pcsI a collection of pitch classes.
     */
    PCSet(const PCPitches &pcsI);
    
    /**
     * @brief Adding a pitch class to a collection of a pitch classes in a set.
     * When adding a pitch class, the transmitted value is taken 
     * modulo 12. ([0;11]).
     * @param pc pitch class value.
     */
    void addPc(int pc);

    /**
     * @brief Adding pitch classes from std::initializer_list to a collection of a pitch classes in a set.
     * All added values ​​are taken modulo 12 ([0; 11]).
     * @param pcv list of pitch classes.
     */
    void addPc(const PCInitList &pcv);

    /**
     * @brief Adding pitch classes to a collection of pitch classes from another set of pitch classes.
     * All added values ​​are taken modulo 12 ([0; 11]).
     * @param pcv collection of pitch classes.
     */

    void addPc(const PCPitches &pcv);
    /**
     * @brief Adding pitch classes to a vatirty of pitch classes in a set from another set.
     * All added values ​​are taken modulo 12 ([0; 11]).
     * @param pcv pitch classes set.
     */
    void addPc(const PCSet &pcv);

    /**
     * @brief Removing a pitch class from a set if it exists.
     * @param pc pitch class
     */
    void removePc(int pc);

    /**
     * @brief Removing pitch classes from std::initializer_list from the set if they exist.
     * @param pcv collection of pitch classes.
     */
    void removePc(const PCInitList &pcv);

    /**
     * @brief Calculation of a matrix of the selected type based on the given set. Saves the calculated matrix.
     * @param type matrix type.
     * @return Calculated matrix if possible; otherwise, an empty matrix.
     */
    const PCMatrix &calculateMatrix(PCCalc::MatrixType type);
    
    /**
     * @brief Transposing a set by a specific value relative to its current transposition.
     * @param n transposition magnification value.
     * @return A reference to this set.
     */
    PCSet &Tn(int n);

    /**
     * @brief Sets the transposition value of the set, regardless of its current transposition. 
     * @param n New transposition value. 
     * @return A reference to this set.
     */
    PCSet &setTn(int n);

    /**
     * @brief Inversion of the pitch classes in this set. 
     * @return A reference to this set.
     */
    PCSet &TI();

    /**
     * @brief Inversion of the pitch classes in this set, followed by transposition. 
     * Transposition is performed after the inversion. 
     * @param n The transposition interval to be applied after the inversion. 
     * @return A reference to this set.
    */
    PCSet &TI(int n);

    /**
     * @brief Fill the interval class vector based on the given set. 
     * @return A new instance of an interval classes vector.
     */
    ICVector fillICVector() const;

    /**
     * @brief Fill the passed interval classes vector based on this set. 
     * @param icv A reference to an interval class vector.
     * @return A reference to provided interval class vector.
     */
    ICVector &fillICVector(ICVector &icv) const;

    /**
     * @brief Getting a prime form of a set. 
     * @return A prime form of the set.
     */
    PCPitches getPrimeForm() const;

    /**
     * @brief Getting a normal form of a set. 
     * @return A normal form of the set.
     */
    PCPitches getNormalForm() const;

    /**
     * @brief Getting Forte number of set-class of this set or empty string if incorrect idx;
     * @return Forte number;
     */
    PCString getForteNumber() const;

    /**
     * @brief Filling out a set based on a prime form of the set class based on the passed fort number. 
     *Fort number is not verified. If the number is incorrect, the set of pitch classes becomes empty, 
     * and the error code is written to m_forteTableIdx.
     * @param number Forte number;
     * @return Result code (0 for success)
     */
    int adjustSetByNumber(const PCString &number);

    /**
     * @brief Adjusting a Forte number, transposition, and inversion based on the content of the collection of pitch classes of this set. 
     * If the collection of pitch classes does not correspond to any Forte number, the state of the set remains unchanged.
     * @return Search result: Forte table index or error code
     */
    int adjustNumberBySet();

    /**
     * @brief Returns the size of the collection of pitch classes for the this set.
     * @return Size
     */
    size_t size() const;

    /**
     * @brief Checks whether a pitch class is contained within a this set.
     * @param pc Pitch class
     * @return True if pc is in set
     */
    bool contains(int pc) const;

    /**
     * @brief Finds all subsets of a given set (sets of size no bigger than this one) of the specified size.
     * If the size is specified incorrectly, an empty vector is returned.
     * @param n Subsets size.
     * @return A vector of subsets of a given size.
     */
    std::vector<PCSet> subSets(size_t n)const;

    /**
     * @brief Finds all supsets of a given set (sets of size no smaller than this one) of the specified size.
     * If the size is specified incorrectly, an empty vector is returned.
     * @param n Supsets size.
     * @return A vector of supsets of a given size.
     */
    std::vector<PCSet> supSets(size_t n)const;

    /**
     * @brief Get the Forte Table Idx.
     * @return int 
     */
    int getForteTableIdx() const;

    /**
     * @brief Returns the transposition value of the set relative to the prime form of its set class
     * (relative to the inverted prime form if the set is inverted).
     * @return Transposition value in the range [0; 11].
     */
    int getTn() const;

    /**
     * @brief Checks whether the set is obtained from the inverted prime form of its set class.
     * @return true if the set is inverted.
     */
    bool isInverted() const;
    
    PCSet &operator=(const PCSetClass& other);
    PCSet &operator=(const PCPitches& other);
    PCSet &operator=(const PCInitList& other);
    bool operator==(const PCSet &other) const;
    bool operator==(const PCPitches &other) const;
    bool operator==(const PCInitList &other) const;
    bool operator!=(const PCSet &other) const;
    bool operator!=(const PCPitches &other) const;
    bool operator!=(const PCInitList &other) const;
    PCSet operator+(const PCSet &other) const;
    PCSet operator+(const PCPitches &other) const;
    PCSet operator+(const PCInitList &other) const;
    PCSet& operator+=(const PCSet &other);
    PCSet& operator+=(const PCPitches &other);
    PCSet& operator+=(const PCInitList &other);
    friend std::ostream& operator<<(std::ostream &os, const PCSet &set);

    /**
     * @brief Clearing the collection of pitch classes.
     */
    void clear();
    
private:
    /**
     * @brief Clearing the association of this set with its set class, and clearing the corresponding fields.
     */
    void unverifie();

    PCPitches m_pcs;                            ///< collection of pitch classes
    PCMatrix m_matrix;                          ///< Last calculated matrix
    int m_forteTableIdx{PCCalc::PC_UNVERIFIED}; /// The index of the set class to which this class belongs, and by which it is located in the Forte table
    int m_T{0};                                 ///< Transpose Value
    bool m_I{false};                            ///< Presence of inversion
};
