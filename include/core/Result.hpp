#pragma once

#include <optional>
#include <string>
#include <utility>

namespace citadels::core {

// Lightweight Result type for expected (non-exceptional) rule-validation failures.
// Engine code uses this instead of exceptions for illegal player actions so callers
// (CLI/AI) are forced to check and handle rather than relying on try/catch.
template <typename E>
class VoidResult {
public:
    static VoidResult ok() { return VoidResult(std::nullopt); }
    static VoidResult fail(E error) { return VoidResult(std::move(error)); }

    bool isOk() const { return !error_.has_value(); }
    explicit operator bool() const { return isOk(); }
    const E& error() const { return *error_; }

private:
    explicit VoidResult(std::optional<E> error) : error_(std::move(error)) {}
    std::optional<E> error_;
};

template <typename T, typename E>
class Result {
public:
    static Result ok(T value) { return Result(std::move(value), std::nullopt); }
    static Result fail(E error) { return Result(std::nullopt, std::move(error)); }

    bool isOk() const { return value_.has_value(); }
    explicit operator bool() const { return isOk(); }

    const T& value() const { return *value_; }
    T& value() { return *value_; }
    const E& error() const { return *error_; }

private:
    Result(std::optional<T> value, std::optional<E> error)
        : value_(std::move(value)), error_(std::move(error)) {}
    std::optional<T> value_;
    std::optional<E> error_;
};

} // namespace citadels::core
