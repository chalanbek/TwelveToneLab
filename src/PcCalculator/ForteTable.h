#pragma once
#include <vector>
#include <string>
#include <string>
#include <initializer_list>

#include "PCDefines.h"
#include "PCSetClass.h"

struct PCPitches;
struct PCSetClass;
class PCSet;

namespace PCCalc{
    /**
     * @brief Validates the Forte number.
     * 
     * The function does not take spaces into account, so there is no guarantee that a string that passes the check is suitable for a direct lookup in the table.
     
     * Only compliance with the rules for formatting a Forte number is checked; passing this check does not guarantee that a set class with that number actually exists in the table.
     * 
     * d-n / n / z+Z / - / other
     * @param num Forte number.
     * @return Validation result.
     */
    bool PCValNum(const PCString &num);

    /**
     * @brief Parses the string and extracts all pitch classes from it.
     * 
     * @param str String
     * @return Pc collection with extracred pcs.
     */
    PCPitches pitchesByString(const PCString &str);

    /**
     * @brief Converts the Fort Number to a standard format: removes all spaces and changes "Z" to lowercase.
     * @param str Forte number
     * @return PCString 
     */
    PCString processFNumString(const PCString &str);

    /**
     * @brief Performs a search in the Forte table using the provided number and returns true if the search is successful.
     * @param number Forte number
     * @return true 
     * @return false 
     */
    bool forteNumberCorrect(const PCString &number);

    /**
     * @brief A class for storing a Forte table and searching within it.
     * 
     */
    class ForteTable{
    public:
        ForteTable() = delete;
        ForteTable(std::initializer_list<PCSetClass> table);

        /**
         * @brief Return count of set classes in Forte table (208 according to the Allen Forte’s theory). 
         * @return size_t
         */
        size_t size() const;

        /**
         * @brief Returns the ID of a set-class object in the Forte table by its Forte number, or an error number.
         * @param forteNumber Forte number.
         * @return Id or error number.
         */
        int idxByNumber(const PCString &forteNumber);

        /**
         * @brief Returns the ID of the set-class object by the provided set-class object, or an error number.
         * @param set Set class.
         * @return Id or error number.
         */
        int idxBySet(const PCSetClass &set) const;

        /**
         * @brief Returns the ID of the set-class object in the Forte table to which the provided set belongs, or an error number.
         * @param set Set.
         * @return Id or error number.
         */
        int idxBySet(const PCSet &set) const;

        /**
         * @brief Returns the ID of the set-class object in the Forte table by provided pcs collection content, or an error number.
         * @param set Pcs collection.
         * @return Id or error number.
         */
        int idxBySet(const PCPitches &pitches) const;

        /**
         * @brief Returns the ID of the set-class object in the Forte table by provided pcs collection content, or an error number.
         * @param set Pcs collection.
         * @return Id or error number.
         */
        int idxBySet(const PCInitList &pitches) const;

        /**
         * @brief Get the set-class by its Fote number.
         * 
         * In case of an incorrect Forte number, a special set class is returned with an empty pc collection and PC_WRONG_IDX as the number.
         * @param forteNumber Forte number
         * @return const PCSetClass& 
         */
        const PCSetClass &getSetClassByNum(const PCString &forteNumber);

        /**
         * @brief Returns the ID of a set-class object in the Forte table by its Forte number, or an error number.
         * 
         * Wrapper for a ForteTable::idxByNumber.
         * @param forteNumber Forte number.
         * @return Id or error number.
         */
        int operator[](const PCString &forteNumber);
        
        /**
         * @brief Returns a set-class object by its Forte number, or a special set-class object in a case of incorrect Forte number.
         * 
         * @param forteNumber Forte number.
         * @return Set class object.
         */
        const PCSetClass &operator[](int idx) const;

        /**
         * @brief Get the set-class by its Fote number, or a special set-class object in a case of incorrect Forte number.
         * 
         * Wrapper for a ForteTable::getSetClassByNum.
         * @param forteNumber Forte number
         * @return const PCSetClass& 
         */
        const PCSetClass &operator()(const PCString &forteNumber);
    private:
        const std::vector<PCSetClass> m_setClasses; ///< A table containing all set classes.
        PCString m_lastNumberSought;
        PCString m_lastProcNumberSought;
        int m_lastIdxSought;
    };
    extern ForteTable forteTable; /// Forte table instance, used in key PCSet methods.
}