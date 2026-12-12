#pragma once
#include <vector>
#include <iostream>
#include "PCDefines.h"
#include "PCPitches.h"

/// @brief Square table of pitch-class values.
using PCMatrixData = std::vector<std::vector<int>>;
struct PCPitches;

/**
 * @brief A class that calculates and stores a pitch-class matrix of the selected type for a pc set.
 * The first row of the matrix is built from the normalized set (x), the first column from the set itself or its normalized inversion (y), depending on the matrix type.
 */
class PCMatrix{
public:
    /// @brief Calculates the matrix of the current type for the given set and returns it; if the type is undefined or the set size is invalid, the matrix stays empty.
    const PCMatrix &calculate(const PCPitches &pcs);
    /// @brief Sets the type of matrix that will be calculated by the next calculate() call.
    void setType(PCCalc::MatrixType type);
    /// @brief Returns the calculated matrix cells (an empty table if nothing has been calculated).
    const PCMatrixData &getMatrixData() const;
    /// @brief Returns the pitches that label the columns of the matrix (the normalized set).
    const PCPitches &getX() const;
    /// @brief Returns the pitches that label the rows of the matrix (the normalized set, or its normalized inversion for the "y inversion" types).
    const PCPitches &getY() const;
    /// @brief Returns the matrix dimension n (the matrix is n by n); 0 if the matrix is empty.
    size_t size() const;
    /// @brief Clears the matrix cells and both sets of labels; the matrix type is kept.
    void clear();
    bool operator==(const PCMatrixData &other) const;
    bool operator!=(const PCMatrixData &other) const;
    friend std::ostream &operator<<(std::ostream &os, const PCMatrix &matrix);
private:
    /// @brief Cell function of the transposition matrices: the difference f - s, reduced modulo 12.
    static int tMatrixFunction(int f, int s);
    /// @brief Cell function of the inversion matrices: the sum f + s, reduced modulo 12.
    static int iMatrixFunction(int f, int s);
    /// @brief The calculated cells of the matrix.
    PCMatrixData m_matrixData;
    /// @brief The type of matrix to calculate.
    PCCalc::MatrixType m_type {PCCalc::PCMUndefined};
    /// @brief The pitches along the first row (column labels).
    PCPitches m_x;
    /// @brief The pitches along the first column (row labels).
    PCPitches m_y;
};