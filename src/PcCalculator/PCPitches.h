#pragma once
#include <iterator>
#include "PCDefines.h"

class PCSet;

namespace PCCalc{
    /**
     * @brief A function for normalizing a pitch class (taking the value of a number modulo 12).
     * @param n value
     * @return Normalized value.
     */
    inline int pcNNorm(int n){
        while(n < 0)n += 12;
        while(n > 11)n -= 12;
        return n;
    }

    /**
     * @brief A function that checks the size of a set. 
     * It returns true if the set's size falls within the range [3, 9].
     * @param n set size.
     * @return true 
     * @return false 
     */
    inline bool checkSetSize(int n){
        return (n >= 3 && n <= 9);
    }

    /**
     * @brief Checks the pitch-class value. 
     * Returns true if the value lies within the range [0; 11].
     * @param pc 
     * @return true 
     * @return false 
     */
    inline bool checkPcVal(int pc){
        return (pc >= 0 && pc <= 11);
    }
}

struct PCSetClass;

/**
 * @brief A structure representing a collection of pitch classes and providing basic functions for working with them.
 */
struct PCPitches{
public:
    using iterator = typename PCVector::iterator;
    using const_iterator = typename PCVector::const_iterator;

    iterator begin() {return m_pcs.begin();}
    iterator end() {return m_pcs.end();}
    const_iterator begin() const {return m_pcs.begin();}
    const_iterator end() const {return m_pcs.end();}

    PCPitches() = default;

    /**
     * @brief Creates an instance of a collection of pitch classes based on the contents of an std::initializer_list. Invalid or duplicate pitch classes are ignored.
     * @param pitches pitch classes.
     */
    PCPitches(const PCInitList &pitches);

    /**
     * @brief Creates an instance of a collection of pitch classes based on the contents of a vector. Invalid or duplicate pitch classes are ignored.
     * @param pitches pitch classes
     */
    PCPitches(const PCVector &pitches);

    /**
     * @brief Returns the number of pitch classes in the collection.
     * @return Size. 
     */
    size_t size() const;

    /**
     * @brief Constructs a string based on the contents of this pcs collection. Pcs are separated by spaces.
     * @return String
     */
    PCString toString() const;

    /**
     * @brief Constructs a string based on the contents of this pcs collection. Pcs are NOT separated by spaces.
     * @return String
     */
    PCString toCompactString() const;
    
    /**
     * @brief Constructs a string based on the contents of a pcs collection. 
     * Pitch classes 10 and 11 are represented as "t" and "e" respectively.
     * @param pcs Collection of pitch classes.
     * @param compact If true, pcs are NOT separated by spaces; otherwise they are separated by spaces.
     * @return String
     */
    static PCString toStringCommon(const PCPitches &pcs, bool compact);

    /**
     * @brief Compares two collections of pitch classes by their compactness starting from the given positions.
     * Used to determine the most compact rotation of a set.
     * @param a First collection of pitch classes.
     * @param sa Starting position in the first collection.
     * @param b Second collection of pitch classes.
     * @param sb Starting position in the second collection.
     * @return -1 if the first is more compact, 1 if the second is more compact, 0 if they are equal.
     */
    static int compareCompactness(const PCVector &a, size_t sa, const PCVector &b, size_t sb);

    /**
     * @brief Compares two collections of pitch classes by their compactness starting from the beginning.
     * @param a First collection of pitch classes.
     * @param b Second collection of pitch classes.
     * @return -1 if the first is more compact, 1 if the second is more compact, 0 if they are equal.
     */
    static int compareCompactness(const PCVector &a, const PCVector &b);

    /**
     * @brief Brings the collection to a normal form in place.
     * @return A reference to this collection.
     */
    PCPitches &normalize();

    /**
     * @brief Returns a copy of this collection brought to its normal form.
     * 
     * Does not modify the state of the object.
     * @return Normal form of the collection.
     */
    PCPitches normalize() const;

    /**
     * @brief Inverts the pitch classes in this collection in place (maps each pc to 12 - pc modulo 12).
     * @return A reference to this collection.
     */
    PCPitches &invert();

        /**
     * @brief Returns an inverted copy of this collection.
     * 
     * Does not modify the state of the object.
     * @return Inverted collection.
     */
    PCPitches invert() const;

        /**
     * @brief Brings the collection to its prime form in place.
     * 
     * @return A reference to this collection.
     */
    PCPitches &primalise();

    /**
     * @brief Returns a copy of this collection brought to its prime form.
     * 
     * Does not modify the state of the object.
     * @return Prime form of the collection.
     */
    PCPitches primalise()const;

    /**
     * @brief Checks whether a pitch class is contained within this collection.
     * @param pc Pitch class.
     * @return true
     * @return false
     */
    bool contains(int pc) const;

    /**
     * @brief Adds a pitch class to the collection if it is valid and not already present.
     * @param pc Pitch class.
     */
    
    void addPc(int pc);

    /**
     * @brief Adds pitch classes from an std::initializer_list to the collection. Invalid or duplicate pcs are ignored.
     * @param pcv Collection of pitch classes.
     */
    void addPc(const PCInitList &pcv);

    /**
     * @brief Adds pitch classes from another pcs collection to this collection. Invalid or duplicate pcs are ignored.
     * @param pcv Collection of pitch classes.
     */
    void addPc(const PCPitches &pcv);

    /**
     * @brief Adds pitch classes from a vector to the collection. Invalid or duplicate pcs are ignored.
     * @param pcv Collection of pitch classes.
     */
    void addPc(const PCVector &pcv);

    /**
     * @brief Removes a pitch class from the collection if it exists.
     * @param pc Pitch class.
     */
    void removePc(int pc);

    /**
     * @brief Removes pitch classes from an std::initializer_list from the collection if they exist.
     * @param pcv Collection of pitch classes.
     */
    void removePc(const PCInitList &pcv);

    /**
     * @brief Transposes the collection by a given value in place.
     * 
     * @param n Transposition value.
     */
    void Tn(int n);

    /**
     * @brief Clears the collection of pitch classes.
     */
    void clear();

    /**
     * @brief Checks whether this collection can be obtained from another one by means of transposition.
     * 
     * @param other Other collection of pitch classes.
     * @return true if the collections are transpositionally equivalent, false otherwise.
     */
    bool compByTn(const PCPitches &other) const;

    /**
     * @brief Checks whether this collection can be obtained from another one by means of inversion followed by transposition.
     * 
     * @param other Other collection of pitch classes.
     * @return true if the collections are inversionally equivalent, false otherwise.
     */
    bool compByIn(const PCPitches &other) const;

    /**
     * @brief Returns a collection containing all twelve pitch classes.
     * @return A filled collection of pitch classes.
     */
    static PCPitches filledPCPitches();

    bool operator==(const PCPitches& other) const;
    bool operator==(const PCInitList& other) const;
    bool operator!=(const PCPitches& other) const;
    bool operator!=(const PCInitList& other) const;
    PCPitches &operator=(const PCSetClass& other);
    PCPitches &operator=(const PCVector& other);
    PCPitches &operator=(const PCInitList& other);
    PCPitches operator+(const PCInitList& other) const;
    PCPitches operator+(const PCPitches& other) const;
    int operator[](int idx) const;
    friend std::ostream& operator<<(std::ostream& os, const PCPitches& pitches);

private:
    PCVector m_pcs; ///< Set classes of this collection.
};