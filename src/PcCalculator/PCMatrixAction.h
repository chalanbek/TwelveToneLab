#pragma once
#include <optional>
#include "PCAction.h"

/**
 * @brief Places a matrix block on the analysis canvas.
 * The block stores the normal form of the current set and the current matrix type at the moment of execution.
 */
class AddMatrixToCanvasAction final : public PCAction{
public:
    /**
     * @param index Position on the canvas (clamped to the valid range).
     */
    explicit AddMatrixToCanvasAction(int index);

    /**
     * @brief Checks whether a matrix block can be created from the current state of the context.
     * It requires a selected matrix type and a set of a valid size.
     */
    static bool canCreate(const PCContext &context);

    bool execute(PCContext &context) override;
    void cancel(PCContext &context) override;

private:
    int m_index;
    int m_position = 0;
    std::optional<AnalysisItem> m_item;
};
