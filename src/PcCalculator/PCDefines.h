#pragma once
#include <vector>
#include <string>
#include <array>
#include <cstdint>
#include <memory>

constexpr size_t IC_VEC_SIZE = 6;

/**
 * @brief A macro used in tests to conveniently initialize PCInitList without the need for extra parentheses.
 */
#define PC_INIT_LIST_TR(...) (PCInitList{__VA_ARGS__})
/**
 * @brief A macro used in tests for convenient initialization of an ic vector.
 */
#define ICVECTOR_TR(p1, p2, p3, p4, p5, p6) (ICVector{p1, p2, p3, p4, p5, p6})

using PCString   = std::string;
using PCVector   = std::vector<int>;
using ICVector   = std::array<int, IC_VEC_SIZE>;
// using PCMatrix   = std::vector<std::vector<int>>;
using PCInitList = std::initializer_list<int>;
using PCBytes    = std::vector<std::uint8_t>;
using PCBytesPtr = std::shared_ptr<const PCBytes>;

/**
 * @namespace PCCalc
 * @brief A namespace that provides tools for working with the Forte table, as well as certain utility functions for handling pc sets.
 */
namespace PCCalc{
    
    /// @brief Type of pitch-class matrix being calculated.
    enum MatrixType{
        PCMUndefined = -1,
        PCMT,
        PCMI,
        PCMTyInv,
        PCMIyInv
    };
    
    /// @brief Set type based on its size.
    enum SetType{
        PCstUNDEFINED = -1,
        PCstTRICHORD = 3,
        PCstTETRACHORD,
        PCstPENTACHORD,
        PCstHEXACHORD,
        PCstSEPTACHORD,
        PCstOCTACHORD,
        PCstNONACHORD
    };

    /// @brief Displayed names of matrix types.
    constexpr const char *mTypesNames[] = {
        "Матрица",
        "Матрица транспонирования",
        "Матрица инверсии",
        "Матрица транспонирования с инверсией по y",
        "Матрица инверсии с инверсией по y",
    };

    constexpr int         PC_UNVERIFIED = -1;       /// The value used when a set-class has not been assigned to a set.
    constexpr int         PC_INVALID_F_NUMBER = -2; /// A value used when the provided Forte number does not conform to the standard.
    constexpr int         PC_WRONG_F_NUMBER = -3;   /// The value used when the submitted Forte number complies with the standard but does not match any set-class.
    constexpr int         PC_INVALID_SET = -4;      /// A value used when a set has the correct size but does not correspond to any set class (i.e., it has an incorrect content).
    constexpr int         PC_WRONG_SET_SIZE = -5;   /// A value used when the set size is invalid (i.e., it cannot correspond to any set class).
    constexpr const char *PC_WRONG_IDX = "N/A";     /// A special value used in place of a Forte number when no set class is returned.
}