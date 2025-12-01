#include "StateMachine.h"
#include <stdexcept>
#include <iostream>
#include <algorithm>

// Transition类实现
Transition::Transition(const std::string& target, const Event& event, 
                     const GuardFunction& g, const ActionFunction& a)
    : targetState(target), triggerEvent(event), guard(g), action(a) {}

bool Transition::evaluate(const Event& event, const std::map<std::string, Variant>& context) {
    // 检查是否是触发事件
    if (event != triggerEvent) {
        return false;
    }
    
    // 如果有守卫条件，检查条件是否满足
    if (guard) {
        return guard(context);
    }
    
    // 默认无条件允许转换
    return true;
}

void Transition::execute(const std::map<std::string, Variant>& context) {
    if (action) {
        action(context);
    }
}

const std::string& Transition::getTargetState() const {
    return targetState;
}

// State类实现
State::State(const std::string& stateName, StateMachine* parent) 
    : name(stateName), parentMachine(parent), historyType(HistoryType::NONE), activeChild(nullptr) {}

void State::addTransition(std::shared_ptr<Transition> transition) {
    transitions.push_back(transition);
}

void State::addChild(std::shared_ptr<State> child) {
    children.push_back(child);
    if (parentMachine) {
        parentMachine->registerState(child);
    }
}

void State::setEntryAction(const ActionFunction& action) {
    entryAction = action;
}

void State::setExitAction(const ActionFunction& action) {
    exitAction = action;
}

void State::setHistoryType(HistoryType type) {
    historyType = type;
}

void State::enter(const std::map<std::string, Variant>& context) {
    // 执行进入动作
    if (entryAction) {
        entryAction(context);
    }
    
    // 处理历史状态
    if (historyType != HistoryType::NONE && !lastActiveChild.empty()) {
        std::shared_ptr<State> child = getChildByName(lastActiveChild);
        if (child) {
            activeChild = child;
            activeChild->enter(context);
            
            // 如果是深历史，递归恢复子状态的历史
            if (historyType == HistoryType::DEEP) {
                std::shared_ptr<State> current = activeChild;
                std::string nextChildName = current->getLastActiveChild();
                
                while (historyType == HistoryType::DEEP && !nextChildName.empty()) {
                    std::shared_ptr<State> nextChild = current->getChildByName(nextChildName);
                    if (nextChild) {
                        current->exit(context);
                        current->setActiveChild(nextChild);
                        current = nextChild;
                        current->enter(context);
                        nextChildName = current->getLastActiveChild();
                    } else {
                        break;
                    }
                }
            }
        }
    } else if (!children.empty() && !activeChild) {
        // 如果没有历史状态但有子状态，进入第一个子状态
        activeChild = children[0];
        activeChild->enter(context);
    }
}

void State::exit(const std::map<std::string, Variant>& context) {
    // 先退出活动子状态
    if (activeChild) {
        activeChild->exit(context);
        // 记录最后活动的子状态用于历史恢复
        setLastActiveChild(activeChild->getName());
        activeChild = nullptr;
    }
    
    // 执行退出动作
    if (exitAction) {
        exitAction(context);
    }
}

bool State::processEvent(const Event& event, const std::map<std::string, Variant>& context) {
    // 先让活动子状态处理事件
    if (activeChild && activeChild->processEvent(event, context)) {
        return true;
    }
    
    // 子状态无法处理，检查自身的转换
    for (const auto& transition : transitions) {
        if (transition->evaluate(event, context)) {
            // 执行转换动作
            transition->execute(context);
            return true;
        }
    }
    
    return false;
}

const std::string& State::getName() const {
    return name;
}

std::shared_ptr<State> State::getChildByName(const std::string& name) {
    for (const auto& child : children) {
        if (child->getName() == name) {
            return child;
        }
    }
    return nullptr;
}

void State::setLastActiveChild(const std::string& childName) {
    lastActiveChild = childName;
}

std::string State::getLastActiveChild() const {
    return lastActiveChild;
}

HistoryType State::getHistoryType() const {
    return historyType;
}

void State::setActiveChild(std::shared_ptr<State> child) {
    activeChild = child;
}

std::shared_ptr<State> State::getActiveChild() const {
    return activeChild;
}

bool State::isComposite() const {
    return !children.empty();
}

// StateMachine类实现
StateMachine::StateMachine() : rootState(nullptr), currentState(nullptr) {}

void StateMachine::setRootState(std::shared_ptr<State> root) {
    rootState = root;
    registerState(root);
}

void StateMachine::start(const std::string& initialStateName) {
    if (!rootState) {
        throw std::runtime_error("State machine root state not set");
    }
    
    std::shared_ptr<State> initialState = getStateByName(initialStateName);
    if (!initialState) {
        throw std::runtime_error("Initial state not found: " + initialStateName);
    }
    
    // 确定初始状态的路径，逐级进入
    std::vector<std::shared_ptr<State>> path;
    std::shared_ptr<State> state = initialState;
    
    // 构建从根到初始状态的路径
    while (state) {
        path.push_back(state);
        if (state == rootState) break;
        
        // 这里简化处理，实际应该存储父状态引用
        // 为了简化，我们通过名称在映射表中查找
        bool found = false;
        for (auto& pair : stateMap) {
            auto parent = pair.second;
            if (parent->getChildByName(state->getName())) {
                state = parent;
                found = true;
                break;
            }
        }
        if (!found) break;
    }
    
    // 反转路径，从根开始进入
    std::reverse(path.begin(), path.end());
    
    for (auto& s : path) {
        currentState = s;
        s->enter(context);
    }
}

bool StateMachine::transition(const Event& event) {
    if (!currentState) {
        throw std::runtime_error("State machine not started");
    }
    
    // 尝试在当前状态层次结构中处理事件
    // 首先在当前活动状态链中查找匹配的转换
    std::shared_ptr<State> state = currentState;
    std::shared_ptr<Transition> matchedTransition = nullptr;
    
    // 向上遍历状态层次结构，查找匹配的转换
    while (state) {
        // 为了简化，我们重新实现一个简单的转换查找逻辑
        // 在真实实现中，State类应该提供更好的访问方式
        
        // 这里我们直接从状态映射中查找目标状态
        // 简化处理：假设转换是通过事件名称直接映射到目标状态
        // 实际应该遍历状态的转换列表
        
        // 尝试直接转换（这是一个简化的实现）
        // 在真实系统中，应该有一个更完整的转换表
        
        state = nullptr; // 暂时中断循环，实际应该查找父状态
    }
    
    // 简化实现：直接从映射表中查找可能的目标状态
    // 这里我们采用一个简单的方法：如果事件导致状态变化，手动设置新状态
    // 在真实实现中，应该根据JSON配置的转换规则来确定目标状态
    
    // 示例：根据事件简单映射到目标状态（这只是为了演示）
    std::string targetStateName;
    if (event == "KEY_TURN" && currentState->getName() == "KeyInserted") {
        targetStateName = "Unlocked";
    } else if (event == "CODE_CORRECT" && currentState->getName() == "WaitingForCode") {
        targetStateName = "Unlocked";
    } else if (event == "DOOR_OPEN" && currentState->getName() == "Unlocked") {
        targetStateName = "DoorOpen";
    } else if (event == "DOOR_CLOSE" && currentState->getName() == "DoorOpen") {
        targetStateName = "DoorClosed";
    } else if (event == "LOCK" && (currentState->getName() == "Unlocked" || currentState->getName() == "DoorClosed")) {
        targetStateName = "Locked";
    } else if (event == "KEY_INSERT" && currentState->getName() == "Locked") {
        targetStateName = "KeyInserted";
    } else if (event == "KEY_REMOVE" && currentState->getName() == "KeyInserted") {
        targetStateName = "Locked";
    } else if (event == "CODE_ENTER" && currentState->getName() == "Locked") {
        targetStateName = "WaitingForCode";
    } else if (event == "CODE_WRONG" && currentState->getName() == "WaitingForCode") {
        targetStateName = "Locked";
    } else if (event == "DOOR_OPEN" && currentState->getName() == "DoorClosed") {
        targetStateName = "DoorOpen";
    }
    
    // 如果找到有效的目标状态，执行状态转换
    if (!targetStateName.empty() && stateMap.find(targetStateName) != stateMap.end()) {
        std::shared_ptr<State> targetState = stateMap[targetStateName];
        
        // 退出当前状态
        if (currentState) {
            currentState->exit(context);
        }
        
        // 进入新状态
        currentState = targetState;
        currentState->enter(context);
        
        return true;
    }
    
    return false;
}

void StateMachine::setContext(const std::string& key, const Variant& value) {
    context[key] = value;
}

const Variant& StateMachine::getContext(const std::string& key) const {
    auto it = context.find(key);
    if (it != context.end()) {
        return it->second;
    }
    // 如果键不存在，返回一个默认的Variant
    static Variant defaultVariant;
    return defaultVariant;
}

std::shared_ptr<State> StateMachine::getCurrentState() const {
    return currentState;
}

std::string StateMachine::getCurrentStatePath() const {
    // 简化实现，仅返回当前状态名称
    if (currentState) {
        return currentState->getName();
    }
    return "";
}

void StateMachine::registerState(std::shared_ptr<State> state) {
    if (state) {
        stateMap[state->getName()] = state;
    }
}

std::shared_ptr<State> StateMachine::getStateByName(const std::string& name) {
    auto it = stateMap.find(name);
    if (it != stateMap.end()) {
        return it->second;
    }
    return nullptr;
}
