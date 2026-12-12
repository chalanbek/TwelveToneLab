#pragma once
#include <vector>
#include "PCSet.h"
#include "ForteTable.h"
#include "PCDefines.h"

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
};
