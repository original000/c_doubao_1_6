#ifndef STATEMACHINE_H
#define STATEMACHINE_H

#include <string>
#include <vector>
#include <map>
#include <functional>
#include <memory>
#include <unordered_map>
#include <cassert>

// 前置声明
class State; class Transition; class StateMachine;

// 事件类型
typedef std::string Event;

// 简单的Variant类，用于C++14兼容
class Variant {
private:
public:
    // 将ValueType枚举作为内部类型
    enum Type {
        INT,
        DOUBLE,
        BOOL,
        STRING,
        NONE
    };

private:
    Type type;
    union {
        int intValue;
        double doubleValue;
        bool boolValue;
    } data;
    std::string stringValue;

public:
    Variant() : type(NONE) {}
    
    Variant(int val) : type(INT) {
        data.intValue = val;
    }
    
    Variant(double val) : type(DOUBLE) {
        data.doubleValue = val;
    }
    
    Variant(bool val) : type(BOOL) {
        data.boolValue = val;
    }
    
    Variant(const std::string& val) : type(STRING), stringValue(val) {}
    
    Type getType() const {
        return type;
    }
    
    int getInt() const {
        assert(type == INT);
        return data.intValue;
    }
    
    double getDouble() const {
        assert(type == DOUBLE);
        return data.doubleValue;
    }
    
    bool getBool() const {
        assert(type == BOOL);
        return data.boolValue;
    }
    
    std::string getString() const {
        assert(type == STRING);
        return stringValue;
    }
};

// 条件函数类型
typedef std::function<bool(const std::map<std::string, Variant>&)> GuardFunction;

// 动作函数类型
typedef std::function<void(const std::map<std::string, Variant>&)> ActionFunction;

// 转换类
class Transition {
private:
    std::string targetState;
    Event triggerEvent;
    GuardFunction guard;
    ActionFunction action;

public:
    Transition(const std::string& target, const Event& event, 
               const GuardFunction& g = nullptr, const ActionFunction& a = nullptr);
    
    bool evaluate(const Event& event, const std::map<std::string, Variant>& context);
    void execute(const std::map<std::string, Variant>& context);
    const std::string& getTargetState() const;
};

// 历史状态类型
enum class HistoryType {
    NONE,
    SHALLOW,
    DEEP
};

// 状态类
class State {
private:
    std::string name;
    StateMachine* parentMachine;
    std::vector<std::shared_ptr<State>> children;
    std::vector<std::shared_ptr<Transition>> transitions;
    ActionFunction entryAction;
    ActionFunction exitAction;
    HistoryType historyType;
    std::string lastActiveChild;
    std::shared_ptr<State> activeChild;

public:
    State(const std::string& stateName, StateMachine* parent = nullptr);
    
    void addTransition(std::shared_ptr<Transition> transition);
    void addChild(std::shared_ptr<State> child);
    void setEntryAction(const ActionFunction& action);
    void setExitAction(const ActionFunction& action);
    void setHistoryType(HistoryType type);
    
    // 状态进入/退出
    void enter(const std::map<std::string, Variant>& context);
    void exit(const std::map<std::string, Variant>& context);
    
    // 处理事件
    bool processEvent(const Event& event, const std::map<std::string, Variant>& context);
    
    // 获取状态信息
    const std::string& getName() const;
    std::shared_ptr<State> getChildByName(const std::string& name);
    
    // 历史状态相关
    void setLastActiveChild(const std::string& childName);
    std::string getLastActiveChild() const;
    HistoryType getHistoryType() const;
    
    // 活动子状态管理
    void setActiveChild(std::shared_ptr<State> child);
    std::shared_ptr<State> getActiveChild() const;
    bool isComposite() const;
};

// 层次有限状态机类
class StateMachine {
private:
    std::shared_ptr<State> rootState;
    std::shared_ptr<State> currentState;
    std::map<std::string, Variant> context;
    std::unordered_map<std::string, std::shared_ptr<State>> stateMap;

public:
    StateMachine();
    
    // 设置根状态
    void setRootState(std::shared_ptr<State> root);
    
    // 启动状态机
    void start(const std::string& initialStateName);
    
    // 触发事件
    bool transition(const Event& event);
    
    // 上下文管理
    void setContext(const std::string& key, const Variant& value);
    const Variant& getContext(const std::string& key) const;
    
    // 获取当前状态
    std::shared_ptr<State> getCurrentState() const;
    std::string getCurrentStatePath() const;
    
    // 注册状态到映射表
    void registerState(std::shared_ptr<State> state);
    std::shared_ptr<State> getStateByName(const std::string& name);
};

#endif // STATEMACHINE_H
