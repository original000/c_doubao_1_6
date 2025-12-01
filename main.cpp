#include "StateMachine.h"
#include "JsonParser.h"
#include <iostream>
#include <fstream>
#include <random>
#include <chrono>

// 引用StateMachine.h中定义的类型
using ValueType = Variant::Type;

// 从JSON对象创建状态机
std::shared_ptr<StateMachine> createStateMachineFromJson(const std::string& jsonFilePath) {
    try {
        // 解析JSON文件
        JsonParser parser;
        auto jsonObject = std::dynamic_pointer_cast<JsonObject>(parser.parseFromFile(jsonFilePath));
        auto stateMachine = std::make_shared<StateMachine>();
        
        // 存储所有创建的状态
        std::map<std::string, std::shared_ptr<State>> states;
        
        // 先创建所有状态
        if (jsonObject->hasProperty("states")) {
            auto statesArray = std::dynamic_pointer_cast<JsonArray>(jsonObject->getProperty("states"));
            if (!statesArray) {
                throw std::runtime_error("'states' must be an array");
            }
            
            for (size_t i = 0; i < statesArray->size(); ++i) {
                auto stateObj = std::dynamic_pointer_cast<JsonObject>(statesArray->operator[](i));
                if (!stateObj) {
                    throw std::runtime_error("State must be an object");
                }
                
                if (!stateObj->hasProperty("name")) {
                    throw std::runtime_error("State missing 'name' property");
                }
                
                std::string stateName = std::dynamic_pointer_cast<JsonString>(stateObj->getProperty("name"))->getStringValue();
                auto state = std::make_shared<State>(stateName, stateMachine.get());
                
                // 设置历史类型
                if (stateObj->hasProperty("history")) {
                    std::string history = std::dynamic_pointer_cast<JsonString>(stateObj->getProperty("history"))->getStringValue();
                    if (history == "shallow") {
                        state->setHistoryType(HistoryType::SHALLOW);
                    } else if (history == "deep") {
                        state->setHistoryType(HistoryType::DEEP);
                    }
                }
                
                states[stateName] = state;
            }
        }
        
        // 设置状态机的根状态
        if (jsonObject->hasProperty("rootState")) {
            std::string rootStateName = std::dynamic_pointer_cast<JsonString>(jsonObject->getProperty("rootState"))->getStringValue();
            if (states.find(rootStateName) != states.end()) {
                stateMachine->setRootState(states[rootStateName]);
            } else {
                throw std::runtime_error("Root state not found: " + rootStateName);
            }
        }
        
        // 建立父子关系
        if (jsonObject->hasProperty("states")) {
            auto statesArray = std::dynamic_pointer_cast<JsonArray>(jsonObject->getProperty("states"));
            for (size_t i = 0; i < statesArray->size(); ++i) {
                auto stateObj = std::dynamic_pointer_cast<JsonObject>(statesArray->operator[](i));
                std::string stateName = std::dynamic_pointer_cast<JsonString>(stateObj->getProperty("name"))->getStringValue();
                auto state = states[stateName];
                
                // 添加子状态
                if (stateObj->hasProperty("children")) {
                    auto childrenArray = std::dynamic_pointer_cast<JsonArray>(stateObj->getProperty("children"));
                    if (childrenArray) {
                        for (size_t j = 0; j < childrenArray->size(); ++j) {
                            std::string childName = std::dynamic_pointer_cast<JsonString>(childrenArray->operator[](j))->getStringValue();
                            if (states.find(childName) != states.end()) {
                                state->addChild(states[childName]);
                            }
                        }
                    }
                }
                
                // 添加转换
                if (stateObj->hasProperty("transitions")) {
                    auto transitionsArray = std::dynamic_pointer_cast<JsonArray>(stateObj->getProperty("transitions"));
                    if (transitionsArray) {
                        for (size_t j = 0; j < transitionsArray->size(); ++j) {
                            auto transitionObj = std::dynamic_pointer_cast<JsonObject>(transitionsArray->operator[](j));
                            if (!transitionObj->hasProperty("event") || !transitionObj->hasProperty("target")) {
                                throw std::runtime_error("Transition missing required properties");
                            }
                            
                            std::string event = std::dynamic_pointer_cast<JsonString>(transitionObj->getProperty("event"))->getStringValue();
                            std::string target = std::dynamic_pointer_cast<JsonString>(transitionObj->getProperty("target"))->getStringValue();
                            
                            // 创建守卫函数（这里简化处理，实际可以从JSON配置更复杂的守卫逻辑）
                            GuardFunction guard = nullptr;
                            if (transitionObj->hasProperty("guard")) {
                                // 示例：如果守卫属性存在，我们可以根据不同的配置创建不同的守卫函数
                                // 这里简化实现，仅作为示例
                                guard = [](const std::map<std::string, Variant>& context) {
                                    return true; // 默认允许
                                };
                            }
                            
                            // 创建动作函数（同样简化处理）
                            ActionFunction action = nullptr;
                            if (transitionObj->hasProperty("action")) {
                                action = [](const std::map<std::string, Variant>& context) {
                                    // 动作函数体
                                };
                            }
                            
                            auto transition = std::make_shared<Transition>(target, event, guard, action);
                            state->addTransition(transition);
                        }
                    }
                }
                
                // 设置入口动作
                if (stateObj->hasProperty("entry")) {
                    state->setEntryAction([stateName](const std::map<std::string, Variant>& context) {
                        std::cout << "Entering state: " << stateName << std::endl;
                    });
                }
                
                // 设置出口动作
                if (stateObj->hasProperty("exit")) {
                    state->setExitAction([stateName](const std::map<std::string, Variant>& context) {
                        std::cout << "Exiting state: " << stateName << std::endl;
                    });
                }
            }
        }
        
        return stateMachine;
        
    } catch (const std::exception& e) {
        std::cerr << "Error creating state machine: " << e.what() << std::endl;
        throw;
    }
}

// 门锁状态机测试
void testDoorLockStateMachine(const std::string& jsonFilePath) {
    try {
        // 创建状态机
        auto stateMachine = createStateMachineFromJson(jsonFilePath);
        
        // 设置初始状态
        stateMachine->start("Locked");
        
        // 设置上下文数据
        stateMachine->setContext("attempts", Variant(0));
        stateMachine->setContext("locked", Variant(true));
        
        // 定义可能的事件
        std::vector<Event> possibleEvents = {
            "KEY_INSERT",
            "KEY_TURN",
            "CODE_ENTER",
            "CODE_CORRECT",
            "CODE_WRONG",
            "DOOR_OPEN",
            "DOOR_CLOSE",
            "KEY_REMOVE"
        };
        
        // 设置随机数生成器
        unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
        std::default_random_engine generator(seed);
        std::uniform_int_distribution<int> distribution(0, possibleEvents.size() - 1);
        
        // 模拟1000次随机事件
        std::cout << "Starting 1000 random events simulation..." << std::endl;
        for (int i = 0; i < 1000; ++i) {
            // 随机选择一个事件
            int eventIndex = distribution(generator);
            Event event = possibleEvents[eventIndex];
            
            // 触发事件
            bool result = stateMachine->transition(event);
            
            // 每100次输出一次状态
            if (i % 100 == 0) {
                std::cout << "Event " << i + 1 << ": " << event 
                          << " | Current state: " << stateMachine->getCurrentStatePath() 
                          << " | Transition: " << (result ? "successful" : "failed") << std::endl;
            }
            
            // 更新尝试次数（用于测试）
            if (event == "CODE_WRONG") {
                const Variant& attemptsVar = stateMachine->getContext("attempts");
                int attempts = attemptsVar.getType() == ValueType::INT ? attemptsVar.getInt() : 0;
                stateMachine->setContext("attempts", Variant(attempts + 1));
            } else if (event == "CODE_CORRECT") {
                stateMachine->setContext("attempts", Variant(0));
                stateMachine->setContext("locked", Variant(false));
            } else if (event == "DOOR_CLOSE") {
                stateMachine->setContext("locked", Variant(true));
            }
        }
        
        // 输出最终状态
        std::cout << "\nSimulation completed. Final state: " << stateMachine->getCurrentStatePath() << std::endl;
        const Variant& attemptsVar = stateMachine->getContext("attempts");
        const Variant& lockedVar = stateMachine->getContext("locked");
        int attempts = attemptsVar.getType() == ValueType::INT ? attemptsVar.getInt() : 0;
        bool locked = lockedVar.getType() == ValueType::BOOL ? lockedVar.getBool() : true;
        std::cout << "Final attempts: " << attempts << std::endl;
        std::cout << "Door locked: " << (locked ? "yes" : "no") << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
    }
}

int main() {
    std::string jsonFilePath = "door_lock.json";
    
    try {
        // 测试门锁状态机
        testDoorLockStateMachine(jsonFilePath);
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
