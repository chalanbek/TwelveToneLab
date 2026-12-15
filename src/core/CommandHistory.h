#pragma once
#include <cstddef>
#include <deque>
#include <memory>
#include "PcCalculator/PCAction.h"

class CommandHistory{
public:
    explicit CommandHistory(PCContext &context, std::size_t limit = 100);

    bool execute(std::unique_ptr<PCAction> action);
    bool undo();
    bool redo();
    bool canUndo() const;
    bool canRedo() const;
    void clear();

private:
    void remember(std::unique_ptr<PCAction> action);

    PCContext &m_context;
    std::size_t m_limit;
    std::deque<std::unique_ptr<PCAction>> m_done;
    std::deque<std::unique_ptr<PCAction>> m_undone;
};
