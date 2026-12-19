#pragma once
#include "PCSet.h"
#include "PCDefines.h"

/**
 * @brief A result of the analysis of a pitch-class set: its Forte number, normal form, prime form, interval-class vector and optional description.
 */
class PCResult{
public:
    PCResult() = delete;

    /**
     * @brief Construct a new result based on the given set.
     * @param set Set to analyse.
     * @param description Description of the result.
     */
    PCResult(const PCSet &set, const PCString &description = PCString());

    /**
     * @brief Replaces the set of the result and recalculates its forms and interval-class vector.
     * @param set New set.
     */
    void changeSet(const PCSet &set);

    /**
     * @brief Sets the description of the result.
     * @param description New description.
     */
    void setDescription(const PCString &description);

    /**
     * @brief Get the Forte number string.
     * @return const PCString&
     */
    const PCString &getForteNumber() const;

    /**
     * @brief Get the normal form string.
     * @return const PCString&
     */
    const PCString &getNormalForm() const;

    /**
     * @brief Get the prime form string.
     * @return const PCString&
     */
    const PCString &getPrimeForm() const;

    /**
     * @brief Get the interval-class vector string.
     * @return const PCString&
     */
    const PCString &getVector() const;

    /**
     * @brief Get the description.
     * @return const PCString&
     */
    const PCString &getDesription() const;

    /**
     * @brief Get the identifier of the result. It stays the same for the whole life of the result, including undo and redo.
     * @return int
     */
    int getId() const;

    const PCSet &getSet() const;

    /**
     * @brief Set the identifier of the result.
     * @param id New identifier.
     */
    void setId(int id);

private:
    /**
     * @brief Fills the string representations of the Forte number, the normal form, the prime form and the interval-class vector.
     */
    void formStrings();

    int m_id{0};                    ///< Identifier of the result.
    PCSet m_set;                    ///< Set of the result.
    ICVector m_vector;              ///< Interval-class vector of the set.
    PCString m_forteNumberString;   ///< String representation of the Forte number.
    PCString m_normalFormString;    ///< String representation of the normal form.
    PCString m_primeFormString;     ///< String representation of the prime form.
    PCString m_vectorString;        ///< String representation of the interval-class vector.
    PCString m_description;         ///< Description of the result.
};