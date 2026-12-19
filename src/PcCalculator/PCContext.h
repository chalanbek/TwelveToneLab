#pragma once
#include <vector>
#include "PCSet.h"
#include "ForteTable.h"
#include "PCDefines.h"
#include "PCResult.h"
#include "PdfState.h"
#include "MidiState.h"
#include "AnalysisState.h"
#include "PCSnapshot.h"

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
     * @brief Changes the subsets type and recalculates the subsets of the current set.
     * @param type new subsets type.
     */
    void setSubSetsType(PCCalc::SetType type);

    /**
     * @brief Changes the supsets type and recalculates the supsets of the current set.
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
     * @brief Inserts an already existing result into the results list at the given position.
     * Nothing happens if the index is out of the range [0; size of the list].
     * @param index Index the inserted result should have.
     * @param result Result to insert.
     */
    void insertResult(int index, const PCResult &result);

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

    /**
     * @brief Returns the subsets of the current set of the selected type.
     * The list is empty if the type is not selected or does not fit the current set.
     * @return Subsets list.
     */
    const std::vector<PCSet> &getSubSets() const;

    /**
     * @brief Returns the supsets of the current set of the selected type.
     * The list is empty if the type is not selected or does not fit the current set.
     * @return Supsets list.
     */
    const std::vector<PCSet> &getSupSets() const;

    /**
     * @brief Returns the text for the subsets field: normal forms of the subsets, each on a new line, or an error message if the selected type does not fit the current set.
     * @return Subsets text.
     */
    const PCString &getSubSetsText() const;

    /**
     * @brief Returns the text for the supsets field: normal forms of the supsets, each on a new line, or an error message if the selected type does not fit the current set.
     * @return Supsets text.
     */
    const PCString &getSupSetsText() const;

    /**
     * @brief Checks whether the current set contains the given pitch class.
     * @param pc Pitch class.
     * @return true if the pitch class is in the current set, false otherwise.
     */
    bool contains(int pc) const;

    /**
     * @brief Adds a pitch class to the current set and updates the context.
     * Invalid or already present pitch classes are ignored.
     * @param pc Pitch class.
     */
    void addPc(int pc);

    /**
     * @brief Removes a pitch class from the current set and updates the context.
     * Pitch classes that are not present in the current set are ignored.
     * @param pc Pitch class.
     */
    void removePc(int pc);

    /**
     * @brief Transposes the current set by the given number of semitones and updates the context.
     * @param n Transposition value in semitones.
     */
    void transpose(int n);

    /**
     * @brief Inverts the current set (maps every pitch class to its negative modulo 12) and updates the context.
     */
    void invert();

    /**
     * @brief Returns the normal form of the current set.
     * @return Normal form of the current set.
     */
    PCPitches getNormalForm() const;

    /**
     * @brief Returns the interval-class vector of the current set.
     * For sets with fewer than two pitch classes all components are zero.
     * @return Interval-class vector of the current set.
     */
    ICVector getIcVector() const;

    /**
     * @brief Returns the Forte number of the Z-mate of the set class of the current set.
     * @return Forte number of the Z-mate, or an empty string if the current set has no Z-mate.
     */
    PCString getZMateNumber() const;

    /**
     * @brief Replaces the current set with the set of the Z-mate set class, keeping the transposition and the inversion the set has relative to its prime form.
     * Nothing happens if the current set has no Z-mate.
     */
    void applyZMate();

    /**
     * @brief Sets the display name of the document.
     * @param name New name.
     */
    void setName(const PCString &name);

    /**
     * @brief Returns the display name of the document.
     * @return Name of the document.
     */
    const PCString &getName() const;

    /**
     * @brief Sets the path of the file the document is stored in.
     * @param path New path; an empty string means that the document has no file yet.
     */
    void setPath(const PCString &path);

    /**
     * @brief Returns the path of the file the document is stored in.
     * @return Path of the file, or an empty string if the document has no file yet.
     */
    const PCString &getPath() const;

    /**
     * @brief Checks whether the document is associated with a file.
     * @return true if the path is not empty.
     */
    bool hasPath() const;

    /**
     * @brief Marks the document as modified or unmodified since the last save.
     * @param modified New state of the flag.
     */
    void setModified(bool modified);

    /**
     * @brief Checks whether the document has unsaved changes.
     * @return true if the document is modified.
     */
    bool isModified() const;

    const PdfState &getPdf() const;
    void setPdf(const PdfState &pdf);
    void addPdfMark(const PdfMark &mark);
    void removeLastPdfMark();
    const PdfStyle &getPdfStyle() const;
    void setPdfStyle(const PdfStyle &style);

    const MidiState &getMidi() const;
    void setMidi(const MidiState &midi);

    /**
     * @brief Returns the state of the analysis section: text blocks and the blocks placed on the canvas.
     * @return Analysis state.
     */
    const AnalysisState &getAnalysis() const;

    /**
     * @brief Finds a recorded result by its identifier.
     * @param id Identifier of the result.
     * @return Pointer to the result, or nullptr if there is none.
     */
    const PCResult *findResult(int id) const;

    /**
     * @brief Finds a text block by its identifier.
     * @param id Identifier of the text block.
     * @return Pointer to the text block, or nullptr if there is none.
     */
    const AnalysisTextBlock *findTextBlock(int id) const;

    /**
     * @brief Appends a new text block with a fresh identifier.
     * @param text Markdown text of the block.
     * @return Identifier of the created block.
     */
    int addTextBlock(const PCString &text);

    /**
     * @brief Inserts an already existing text block at the given position of the text blocks list.
     * @param index Position (clamped to the valid range).
     * @param block Block to insert.
     */
    void insertTextBlock(int index, const AnalysisTextBlock &block);

    /**
     * @brief Removes the text block and every placement of it on the canvas.
     * @param id Identifier of the text block.
     */
    void removeTextBlock(int id);

    /**
     * @brief Replaces the text of a text block.
     * @param id Identifier of the text block.
     * @param text New text.
     */
    void setTextBlockText(int id, const PCString &text);

    /**
     * @brief Inserts a placement of a block into the canvas.
     * @param index Position on the canvas (clamped to the valid range).
     * @param item Placement to insert.
     */
    void insertAnalysisItem(int index, const AnalysisItem &item);

    /**
     * @brief Removes the placement with the given position from the canvas.
     * @param index Position on the canvas.
     */
    void removeAnalysisItem(int index);

    /**
     * @brief Moves a placement from one position of the canvas to another.
     * @param from Current position.
     * @param to New position.
     */
    void moveAnalysisItem(int from, int to);

    PCCalc::MatrixType getMatrixType() const;
    PCCalc::SetType getSubSetsType() const;
    PCCalc::SetType getSupSetsType() const;

    PCSnapshot snapshot() const;

    void restore(const PCSnapshot &snapshot);

    const PCString &getUserSetInput() const;
    const PCString &getUserForteNuberInput() const;
    const PCMatrix &getMatrix() const;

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
     * @brief Calculates subsets and supsets of the current set according to the selected types and forms their texts.
     */
    void calculateRelatedSets();

    /**
     * @brief Clears the main fields displayed to the user.
     */
    void clear();

    /**
     * @brief Recalculates the set forms, the matrix and the related sets when the set is changed.
     */
    void recalculateContext();

    /**
     * @brief Verifies the current set against the Forte table, updates the user-facing fields and recalculates the context.
     * Used after the current set has been changed one pitch class at a time.
     */
    void syncWithSet();
    
    PCString m_userForteNumberInput;                              /// The Forte number entered by the user, converted to a standard format.
    PCString m_userSetInput;                                 /// A pitch-class string based on a  set entered by user.
    PCSet m_set;                                             /// Current set
    PCPitches m_primeForm;                                   /// Primal form of current set
    PCPitches m_normalForm;                                  /// Normal form of current set
    PCMatrix m_matrix;                                       /// Last calculated matrix
    PCCalc::MatrixType m_matrixType {PCCalc::PCMUndefined};  /// Selected matrix type
    PCCalc::SetType m_subsetsType {PCCalc::PCstUNDEFINED};   /// Selected subset type
    PCCalc::SetType m_supsetsType {PCCalc::PCstUNDEFINED};   /// Selected supset type
    std::vector<PCSet> m_subsets;                            /// Subsets of the current set of the selected type
    std::vector<PCSet> m_supsets;                            /// Supsets of the current set of the selected type
    PCString m_subsetsText;                                  /// Text displayed in the subsets field
    PCString m_supsetsText;                                  /// Text displayed in the supsets field
    PCString m_name;                                         /// Display name of the document.
    PCString m_path;                                         /// Path of the file of the document (empty if there is none).
    bool m_modified {false};                                 /// Presence of unsaved changes.
    std::vector<PCResult> m_results;                         /// Results recorded for the current document.
    PdfState m_pdf;
    PdfStyle m_pdfStyle;
    MidiState m_midi;
    AnalysisState m_analysis;
    int m_nextResultId {1};                                  /// Identifier the next recorded result will get.
};
