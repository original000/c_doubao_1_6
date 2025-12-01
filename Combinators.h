#ifndef COMBINATORS_H
#define COMBINATORS_H

#include "Parser.h"
#include <tuple>
#include <vector>

namespace Parser {

// 序列组合器：按顺序应用多个解析器 - 特化版本
// 基础顺序组合器 - 空元组
inline ParserFn<std::tuple<>> seq() {
    return [](StringView input) -> Result<std::tuple<>> {
        Result<std::tuple<>> result;
        result.value = Optional<std::tuple<>>();
        result.remaining = input;
        return result;
    };
}

// 两个解析器的seq特化
template<typename T1, typename T2>
struct Seq2Parser {
    ParserFn<T1> p1;
    ParserFn<T2> p2;
    
    Result<std::tuple<T1, T2>> operator()(StringView input) {
        auto result1 = p1(input);
        if (!result1.value.has_value()) {
            Result<std::tuple<T1, T2>> result;
            result.value = Optional<std::tuple<T1, T2>>();
            result.remaining = input;
            return result;
        }
        
        auto result2 = p2(result1.remaining);
        if (!result2.value.has_value()) {
            Result<std::tuple<T1, T2>> result;
            result.value = Optional<std::tuple<T1, T2>>();
            result.remaining = input;
            return result;
        }
        
        Result<std::tuple<T1, T2>> success_result;
        success_result.value = std::make_tuple(std::move(*result1.value), std::move(*result2.value));
        success_result.remaining = result2.remaining;
        return success_result;
    }
};

template<typename T1, typename T2>
ParserFn<std::tuple<T1, T2>> seq(ParserFn<T1> p1, ParserFn<T2> p2) {
    return Seq2Parser<T1, T2>{p1, p2};
}

// 三个解析器的seq特化
template<typename T1, typename T2, typename T3>
struct Seq3Parser {
    ParserFn<T1> p1;
    ParserFn<T2> p2;
    ParserFn<T3> p3;
    
    Result<std::tuple<T1, T2, T3>> operator()(StringView input) {
        auto result1 = p1(input);
        if (!result1.value.has_value()) {
            Result<std::tuple<T1, T2, T3>> result;
            result.value = Optional<std::tuple<T1, T2, T3>>();
            result.remaining = input;
            return result;
        }
        
        auto result2 = p2(result1.remaining);
        if (!result2.value.has_value()) {
            Result<std::tuple<T1, T2, T3>> result;
            result.value = Optional<std::tuple<T1, T2, T3>>();
            result.remaining = input;
            return result;
        }
        
        auto result3 = p3(result2.remaining);
        if (!result3.value.has_value()) {
            Result<std::tuple<T1, T2, T3>> result;
            result.value = Optional<std::tuple<T1, T2, T3>>();
            result.remaining = input;
            return result;
        }
        
        Result<std::tuple<T1, T2, T3>> success_result;
        success_result.value = std::make_tuple(std::move(*result1.value), std::move(*result2.value), std::move(*result3.value));
        success_result.remaining = result3.remaining;
        return success_result;
    }
};

template<typename T1, typename T2, typename T3>
ParserFn<std::tuple<T1, T2, T3>> seq(ParserFn<T1> p1, ParserFn<T2> p2, ParserFn<T3> p3) {
    return Seq3Parser<T1, T2, T3>{p1, p2, p3};
}

// 选择组合器：尝试第一个成功的解析器
template<typename T>
struct AltParser {
    ParserFn<T> first;
    ParserFn<T> second;
    
    Result<T> operator()(StringView input) {
        auto result1 = first(input);
        if (result1.value.has_value()) {
            return result1;
        }
        return second(input);
    }
};

template<typename T>
ParserFn<T> alt(ParserFn<T> first, ParserFn<T> second) {
    return AltParser<T>{first, second};
}

// 多选项组合器（递归模板）
template<typename T, typename... Parsers>
ParserFn<T> alt(ParserFn<T> first, Parsers... rest) {
    return alt(first, alt(rest...));
}

// 零或多个组合器
template<typename T>
struct Many0Parser {
    ParserFn<T> parser;
    
    Result<std::vector<T>> operator()(StringView input) {
        std::vector<T> results;
        StringView remaining = input;
        
        while (true) {
            auto result = parser(remaining);
            if (!result.value.has_value()) {
                break;
            }
            results.push_back(std::move(*result.value));
            remaining = result.remaining;
        }
        
        return {results, remaining};
    }
};

template<typename T>
ParserFn<std::vector<T>> many0(ParserFn<T> parser) {
    return Many0Parser<T>{parser};
}

// 一或多个组合器
template<typename T>
struct Many1Parser {
    ParserFn<T> parser;
    
    Result<std::vector<T>> operator()(StringView input) {
        auto first_result = parser(input);
        if (!first_result.value.has_value()) {
            Result<std::vector<T>> result;
            result.value = Optional<std::vector<T>>();
            result.remaining = input;
            return result;
        }
        
        std::vector<T> results;
        results.push_back(std::move(*first_result.value));
        
        StringView remaining = first_result.remaining;
        while (true) {
            auto result = parser(remaining);
            if (!result.value.has_value()) {
                break;
            }
            results.push_back(std::move(*result.value));
            remaining = result.remaining;
        }
        
        return {results, remaining};
    }
};

template<typename T>
ParserFn<std::vector<T>> many1(ParserFn<T> parser) {
    return Many1Parser<T>{parser};
}

// 分隔列表组合器
template<typename T, typename Sep>
struct SeparatedListParser {
    ParserFn<T> item_parser;
    ParserFn<Sep> sep_parser;
    
    Result<std::vector<T>> operator()(StringView input) {
        auto first_result = item_parser(input);
        if (!first_result.value.has_value()) {
            // 空列表
            return {std::vector<T>{}, input};
        }
        
        std::vector<T> results;
        results.push_back(std::move(*first_result.value));
        
        StringView remaining = first_result.remaining;
        while (true) {
            auto sep_result = sep_parser(remaining);
            if (!sep_result.value.has_value()) {
                break;
            }
            
            auto item_result = item_parser(sep_result.remaining);
            if (!item_result.value.has_value()) {
                break;
            }
            
            results.push_back(std::move(*item_result.value));
            remaining = item_result.remaining;
        }
        
        return {results, remaining};
    }
};

template<typename T, typename Sep>
ParserFn<std::vector<T>> separated_list(ParserFn<T> item_parser, ParserFn<Sep> sep_parser) {
    return SeparatedListParser<T, Sep>{item_parser, sep_parser};
}

// 分隔列表组合器（至少一个元素）
template<typename T, typename Sep>
struct SeparatedList1Parser {
    ParserFn<T> item_parser;
    ParserFn<Sep> sep_parser;
    
    Result<std::vector<T>> operator()(StringView input) {
        auto first_result = item_parser(input);
        if (!first_result.value.has_value()) {
            Result<std::vector<T>> result;
            result.value = Optional<std::vector<T>>();
            result.remaining = input;
            return result;
        }
        
        std::vector<T> results;
        results.push_back(std::move(*first_result.value));
        
        StringView remaining = first_result.remaining;
        while (true) {
            auto sep_result = sep_parser(remaining);
            if (!sep_result.value.has_value()) {
                break;
            }
            
            auto item_result = item_parser(sep_result.remaining);
            if (!item_result.value.has_value()) {
                Result<std::vector<T>> result;
                result.value = Optional<std::vector<T>>();
                result.remaining = sep_result.remaining;
                return result;
            }
            
            results.push_back(std::move(*item_result.value));
            remaining = item_result.remaining;
        }
        
        return {results, remaining};
    }
};

template<typename T, typename Sep>
ParserFn<std::vector<T>> separated_list1(ParserFn<T> item_parser, ParserFn<Sep> sep_parser) {
    return SeparatedList1Parser<T, Sep>{item_parser, sep_parser};
}

// 分隔符包裹组合器
template<typename T, typename Open, typename Close>
struct DelimitedParser {
    ParserFn<Open> open_parser;
    ParserFn<T> content_parser;
    ParserFn<Close> close_parser;
    
    Result<T> operator()(StringView input) {
        auto open_result = open_parser(input);
        if (!open_result.value.has_value()) {
            Result<T> result;
            result.value = Optional<T>();
            result.remaining = input;
            return result;
        }
        
        auto content_result = content_parser(open_result.remaining);
        if (!content_result.value.has_value()) {
            Result<T> result;
            result.value = Optional<T>();
            result.remaining = input;
            return result;
        }
        
        auto close_result = close_parser(content_result.remaining);
        if (!close_result.value.has_value()) {
            Result<T> result;
            result.value = Optional<T>();
            result.remaining = input;
            return result;
        }
        
        return {std::move(*content_result.value), close_result.remaining};
    }
};

template<typename T, typename Open, typename Close>
ParserFn<T> delimited(ParserFn<Open> open_parser, ParserFn<T> content_parser, ParserFn<Close> close_parser) {
    return DelimitedParser<T, Open, Close>{open_parser, content_parser, close_parser};
}

// 前置组合器：忽略前面的解析结果
template<typename T, typename Before>
struct PrecededParser {
    ParserFn<Before> before_parser;
    ParserFn<T> value_parser;
    
    Result<T> operator()(StringView input) {
        auto before_result = before_parser(input);
        if (!before_result.value.has_value()) {
            Result<T> result;
            result.value = Optional<T>();
            result.remaining = input;
            return result;
        }
        
        return value_parser(before_result.remaining);
    }
};

template<typename T, typename Before>
ParserFn<T> preceded(ParserFn<Before> before_parser, ParserFn<T> value_parser) {
    return PrecededParser<T, Before>{before_parser, value_parser};
}

// 后置组合器：忽略后面的解析结果
template<typename T, typename After>
struct TerminatedParser {
    ParserFn<T> value_parser;
    ParserFn<After> after_parser;
    
    Result<T> operator()(StringView input) {
        auto value_result = value_parser(input);
        if (!value_result.value.has_value()) {
            Result<T> result;
            result.value = Optional<T>();
            result.remaining = input;
            return result;
        }
        
        auto after_result = after_parser(value_result.remaining);
        if (!after_result.value.has_value()) {
            Result<T> result;
            result.value = Optional<T>();
            result.remaining = input;
            return result;
        }
        
        Result<T> success_result;
        success_result.value = std::move(*value_result.value);
        success_result.remaining = after_result.remaining;
        return success_result;
    }
};

template<typename T, typename After>
ParserFn<T> terminated(ParserFn<T> value_parser, ParserFn<After> after_parser) {
    return TerminatedParser<T, After>{value_parser, after_parser};
}

// Map转换组合器
template<typename T, typename U>
struct MapParser {
    ParserFn<T> parser;
    std::function<U(const T&)> f;
    
    Result<U> operator()(StringView input) {
        auto result = parser(input);
        if (result.value.has_value()) {
            Result<U> success_result;
            success_result.value = f(*result.value);
            success_result.remaining = result.remaining;
            return success_result;
        }
        Result<U> result_null;
        // 使用默认构造函数创建空的Optional值
        result_null.value = Optional<U>();
        result_null.remaining = input;
        return result_null;
    }
};

template<typename T, typename U>
ParserFn<U> map(ParserFn<T> parser, std::function<U(const T&)> f) {
    return MapParser<T, U>{parser, f};
}

// FlatMap转换组合器 - 修复版本，直接接受lambda
// 注意：在实际使用时，我们需要显式转换lambda为std::function

// 保持原始版本，但让用户在调用时显式转换lambda
template<typename T, typename U>
struct FlatMapParser {
    ParserFn<T> parser;
    std::function<ParserFn<U>(const T&)> f;
    
    Result<U> operator()(StringView input) {
        auto result = parser(input);
        if (result.value.has_value()) {
            ParserFn<U> next_parser = f(*result.value);
            return next_parser(result.remaining);
        }
        Result<U> result_null;
        // 使用默认构造函数创建空的Optional值
        result_null.value = Optional<U>();
        result_null.remaining = input;
        return result_null;
    }
};

// 原始版本
template<typename T, typename U>
ParserFn<U> flat_map(ParserFn<T> parser, std::function<ParserFn<U>(const T&)> f) {
    return FlatMapParser<T, U>{parser, f};
}

} // namespace Parser

#endif // COMBINATORS_H