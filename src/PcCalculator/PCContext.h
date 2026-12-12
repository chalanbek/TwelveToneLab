#pragma once
#include <vector>
#include "PCSet.h"
#include "ForteTable.h"
#include "PCDefines.h"
#include "PCResult.h"

/**
 * @brief A class representing the primary interfaces for user interaction with sets of pitch classes.
 */
class PCContext{
public:
    /**
     * @brief Processes the user's entry of a Forte number and, if the new number is valid, populates the corresponding fields.
     * @param input string with user Forte number input.
     */
    void processUserNumberInput(const PCString &input);

    /**
     * @brief Processes the user's pcs input and, in the event of new content, sets the corresponding fields.
     * @param input string with user set input.
     */
    void processUserSetInput(const PCString &input);

    /**
     * @brief Generates a set based on the checkboxes selected by the user.
     * @param input vector of marked checkboxes.
     */
    void processUserCheckBoxesInput(const PCVector &input);

    /**
     * @brief Changes the matrix type and recalculates it.
     * @param type new matrix type.
     */
    void setMatrixType(PCCalc::MatrixType type);

    /**
     * @brief Changes the subsets type and recalculates it.
     * @param type new subsets type.
     */
    void setSubSetsType(PCCalc::SetType type);

    /**
     * @brief Changes the supsets type and recalculates it.
     * @param type new supsets type.
     */
    void setSupSetsType(PCCalc::SetType type);

    /**
     * @brief Creates a result from the current set and appends it to the results list.
     * The result is created only if the size of the current set is valid.
     * @return Pointer to the created result, or nullptr if the set size is invalid.
     */
    const PCResult *addResult();

    /**
     * @brief Removes the result with the given index from the results list.
     * @param index Index of the result.
     */
    void removeResult(int index);

    /**
     * @brief Moves the result from one position of the results list to another.
     * @param from Index of the result to move.
     * @param to Index the result should have after the move.
     */
    void moveResult(int from, int to);

    /**
     * @brief Sets the description of the result with the given index.
     * @param index Index of the result.
     * @param description New description.
     */
    void setResultDescription(int index, const PCString &description);

    /**
     * @brief Returns the list of recorded results.
     * @return Results list.
     */
    const std::vector<PCResult> &getResults() const;

    const PCString &getUserSetInput() const;
    const PCString &getUserForteNuberInput() const;
    const PCMatrix &getMatrix() const;
    const PCSet &getSet() const;
private:
    /**
     * @brief Fills prime form and normal form of current set.
     */
    void fillSetForms();
    /**
     * @brief Calculates the matrix according to the selected matrix type.
     */
    void calculateMatrix();

    /**
     * @brief Calculates subsets 
     */
    void calculateRelatedSets();

    /**
     * @brief Clears the main fields displayed to the user.
     */
    void clear();

    /**
     * @brief Recalculates the set forms and the matrix when the set is changed.
     */
    void recalculateContext();
    
    PCString m_userForteNumberInput;                              /// The Forte number entered by the user, converted to a standard format.
    PCString m_userSetInput;                                 /// A pitch-class string based on a  set entered by user.
    PCSet m_set;                                             /// Current set
    PCPitches m_primeForm;                                   /// Primal form of current set
    PCPitches m_normalForm;                                  /// Normal form of current set
    PCMatrix m_matrix;                                       /// Last calculated matrix
    PCCalc::MatrixType m_matrixType {PCCalc::PCMUndefined};  /// Selected matrix type
    PCCalc::SetType m_subsetsType {PCCalc::PCstUNDEFINED};   /// Selected subset type
    PCCalc::SetType m_supsetsType {PCCalc::PCstUNDEFINED};   /// Selected supset type
    std::vector<PCResult> m_results;                         /// Results recorded for the current document.
};