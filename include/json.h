#pragma once

#include <map>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

struct Json {
    using Array = std::vector<Json>;
    using Object = std::map<std::string, Json>;
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> value;

    Json() : value(nullptr) {}
    Json(int n) : value(double(n)) {}
    Json(const char* s) : value(std::string(s)) {}
    template<class T> Json(T v) : value(std::move(v)) {}
    template<class T> const T* as() const { return std::get_if<T>(&value); }
    const Json* find(const std::string& key) const;
    std::string dump() const;
    static Json parse(const std::string& text);
};

struct JsonError : std::runtime_error {
    using std::runtime_error::runtime_error;
};
