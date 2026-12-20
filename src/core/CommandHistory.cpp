#include "CommandHistory.h"

#include <algorithm>
#include <utility>

CommandHistory::CommandHistory(PCContext &context, std::size_t limit)
    : m_context(context), m_limit(std::max<std::size_t>(1, limit)){}

bool CommandHistory::execute(std::unique_ptr<PCAction> action){
    if(!action || !action->execute(m_context)) return false;
    m_undone.clear();
    if(m_cleanPosition > m_position) m_cleanPosition = -1;
    ++m_position;
    remember(std::move(action));
    return true;
}

bool CommandHistory::undo(){
    if(!canUndo()) return false;
    std::unique_ptr<PCAction> action = std::move(m_done.back());
    m_done.pop_back();
    action->cancel(m_context);
    m_undone.push_back(std::move(action));
    --m_position;
    return true;
}

bool CommandHistory::redo(){
    if(!canRedo()) return false;
    std::unique_ptr<PCAction> action = std::move(m_undone.back());
    m_undone.pop_back();
    if(!action->execute(m_context)) return false;
    ++m_position;
    remember(std::move(action));
    return true;
}

bool CommandHistory::canUndo() const{ return !m_done.empty(); }

bool CommandHistory::canRedo() const{ return !m_undone.empty(); }

void CommandHistory::clear(){
    m_cleanPosition = isClean() ? 0 : -1;
    m_position = 0;
    m_done.clear();
    m_undone.clear();
}

void CommandHistory::markClean(){ m_cleanPosition = m_position; }

bool CommandHistory::isClean() const{ return m_position == m_cleanPosition; }

void CommandHistory::setLimit(std::size_t limit){
    m_limit = std::max<std::size_t>(1, limit);
    while(m_done.size() > m_limit) m_done.pop_front();
}

void CommandHistory::remember(std::unique_ptr<PCAction> action){
    m_done.push_back(std::move(action));
    if(m_done.size() > m_limit) m_done.pop_front();
}
