// SPDX-FileCopyrightText: 2026 Christian von Elm <christian.von_elm@tu-dresden.de>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <exception>
#include <optional>
#include <string>
#include <utility>
#include <variant>

#include <cstring>

#include <fmt/format.h>

namespace seanerbus
{
// poor mans rust ?
#define RETURN_IF_ERROR(stmt)                                                                      \
    {                                                                                              \
        auto res = stmt;                                                                           \
        if (!res.ok())                                                                             \
        {                                                                                          \
            return Unexpected(res.unwrap_error());                                                 \
        }                                                                                          \
    }

/**
 * The central SeanerBUS Error type.
 */
class Error : public std::exception
{
public:
    /**
     * Constructs a new error
     *
     * @param what Error Description
     * @param error_code Numeric error_code
     */
    Error(std::string what, int error_code = -1) : what_(std::move(what)), error_code_(error_code)
    {
        // TODO: Make the error code compatible
        // with the
        // https://gitlab.seanergys.fz-juelich.de/software/seanerbus-msg/-/merge_requests/3
        // ErrorResV1 proposal
    }

    /**
     * Returns the error description
     */
    const char* what() const noexcept override
    {
        return what_.c_str();
    }

    /**
     * Constructs an error from errno
     */
    static Error from_errno()
    {
        return { strerror(errno), errno };
    }

    /**
     * Returns the error_code of the Error
     */
    int get_error_code() const noexcept
    {
        return error_code_;
    }

private:
    std::string what_;
    int error_code_;
};

/**
 *
 * Exception thrown if you try to unwrap_error() an Expected
 * that is actually ok()
 */
class UnwrapErrorIfOkException : public std::exception
{
public:
    [[nodiscard]] const char* what() const noexcept override
    {
        return "Trying to access Expected.unwrap_error(), but object was in ok() state!";
    }
};

/**
 *
 * Exception thrown if you try to unwrap_ok() an Expected
 * that is actually !ok()
 */
template <class E>
class UnwrapOkIfErrorException : public std::exception
{
public:
    UnwrapOkIfErrorException(const E& err) noexcept
    : what_(fmt::format(
          "Trying to access Expected.unwrap_ok() but object was in !ok() state, error: {}",
          err.what()))

    {
    }

    [[nodiscard]] const char* what() const noexcept override
    {
        return what_.c_str();
    }

private:
    std::string what_;
};

/**
 *
 * Unexpected<E>: A convenience class for constructing Expected<T, E> that contains Errors.
 */
template <class E>
class Unexpected
{
public:
    /**
     * Creates a new Unexpected from the Error e
     * @param e The error to use. ATTENTION: This value is moved into the Unexpected.
     */
    Unexpected(E&& e) noexcept : cont_(std::move(e))
    {
    }

    Unexpected(const E& e) noexcept : cont_(e)
    {
    }

    Unexpected() = delete;

    Unexpected(const Unexpected<E>& other) : cont_(other.cont_.get())
    {
    }

    Unexpected<E>& operator=(const Unexpected<E>& other)
    {
        if (this == *other)
        {
            return *this;
        }
        cont_ = other.cont_;

        return *this;
    }

    Unexpected<E>& operator=(Unexpected<E>&& other) noexcept
    {
        this->cont_ = std::move(other.cont_);

        return *this;
    }

    Unexpected(Unexpected<E>&& other) noexcept : cont_(std::move(other.cont_))

    {
    }

    /**
     * Unwrap the Unexpected, consuming it.
     * It is undefined behavior to unwrap an Unexpected that has already been consumed.
     */
    E&& unwrap_error()
    {
        if (!cont_.has_value())
        {
            throw UnwrapErrorIfOkException();
        }
        return std::move(cont_.value());
    }

    E& get_error()
    {
        return cont_.value();
    }

    const E& get_error() const
    {
        return cont_.value();
    }

    ~Unexpected() = default;

private:
    std::optional<E> cont_;
};

/**
 * Expected<T, E>: a container which can either contain a success object of type T or an
 * error object of type E.
 */
template <class T, class E>
class Expected
{
public:
    /**
     * Constructs a Expected from Unexpected<E>, consuming it.
     *
     * This is used for returning the error case:
     *
     * Expected<OkCase, ErrorCase> foobar()
     * {
     *     return Unexpected(ErrorCase("I'm an error!");
     * }
     */
    Expected(Unexpected<E>&& e) noexcept : cont_(std::move(e).unwrap_error())
    {
    }

    Expected(const Unexpected<E>& e) noexcept : cont_(e.get_error())
    {
    }

    /**
     * Construct an Expected from T, consuming it.
     *
     * This is used for the success case.
     */
    Expected(T&& t) noexcept : cont_(std::move(t))
    {
    }

    Expected(const Expected<T, E>& other) : cont_(other.cont_)
    {
    }

    Expected<T, E>& operator=(const Expected<T, E>& other)
    {
        if (this == &other)
        {
            return *this;
        }
        cont_ = other.cont_;

        return *this;
    }

    Expected(Expected<T, E>&& other) noexcept : cont_(std::move(other.cont_))
    {
    }

    Expected<T, E>& operator=(Expected<T, E>&& other) noexcept
    {
        cont_ = other.cont_;
        return *this;
    }

    /**
     * Checks if the Expected contains the success object
     */
    bool ok() const
    {
        return std::holds_alternative<T>(cont_);
    }

    /**
     * Return the success object if this Expected is ok()
     *
     * Throws UnwrapOkIfErrorException if this Expected contains an error.
     */
    T&& unwrap_ok()
    {
        if (std::holds_alternative<E>(cont_))
        {
            throw UnwrapOkIfErrorException{ std::get<E>(cont_) };
        }

        return std::move(std::get<T>(cont_));
    }

    T& get_ok()
    {

        if (std::holds_alternative<E>(cont_))
        {
            throw UnwrapOkIfErrorException{ std::get<E>(cont_) };
        }

        return std::get<T>(cont_);
    }

    const T& get_ok() const
    {
        if (std::holds_alternative<E>(cont_))
        {
            throw UnwrapOkIfErrorException{ std::get<E>(cont_) };
        }

        return std::get<T>(cont_);
    }

    /**
     * Return the failure object if this Expected is !ok()
     *
     * Throws UnwrapErrorIfOkException if this Expected contains a success.
     */
    E&& unwrap_error()
    {
        if (std::holds_alternative<T>(cont_))
        {
            throw UnwrapErrorIfOkException();
        }

        return std::move(std::get<E>(cont_));
    }

    E& get_error()
    {
        if (std::holds_alternative<T>(cont_))
        {
            throw UnwrapErrorIfOkException();
        }

        return std::get<E>(cont_);
    }

    const E& get_error() const
    {
        if (std::holds_alternative<T>(cont_))
        {
            throw UnwrapErrorIfOkException();
        }

        return std::get<E>(cont_);
    }

    Expected() = delete;
    ~Expected() = default;

private:
    std::variant<T, E> cont_;
};

/**
 * Expected<T, E> specialization for the case where there is no resulting object if the operation
 * succeeded.
 */
template <class E>
class Expected<void, E>
{
public:
    /**
     *
     * Constructs a Expected from Unexpected<E>, consuming it.
     *
     * This is used for returning the error case:
     *
     * Expected<OkCase, ErrorCase> foobar()
     * {
     *     return Unexpected(ErrorCase("I'm an error!");
     * }
     */
    Expected(Unexpected<E>&& e) noexcept : cont_(std::move(e).unwrap_error())
    {
    }

    Expected(const Unexpected<E>& e) noexcept : cont_(e.get_error())
    {
    }

    /**
     * Construct an Expected from T, consuming it.
     *
     * This is used for the success case.
     */
    Expected() noexcept = default;

    /**
     * No copies, we don't know if the underlying T and E can be copied.
     */
    Expected(const Expected<void, E>& other) : cont_(other.cont_)
    {
    }

    Expected<void, E>& operator=(const Expected<void, E>& other)
    {
        if (this == *other)
        {
            return *this;
        }

        this->cont_ = other.cont_;

        return *this;
    }

    Expected(Expected<void, E>&& other) noexcept : cont_(std::move(other.cont_))
    {
    }

    Expected<void, E>& operator=(Expected<void, E>&& other) noexcept
    {
        cont_ = other.cont_;
        return *this;
    }

    bool ok() const
    {
        return !cont_.has_value();
    }

    /**
     * Return the success object if this Expected is ok()
     *
     * Throws UnwrapOkIfErrorException if this Expected contains an error.
     */
    void unwrap_ok()
    {
        if (cont_.has_value())
        {
            throw UnwrapOkIfErrorException{ cont_.value() };
        }
    }

    void get_ok()
    {
        if (cont_.has_value())
        {
            throw UnwrapOkIfErrorException{ cont_.value() };
        }
    }

    /**
     * Return the failure object if this Expected is !ok()
     *
     * Throws UnwrapErrorIfOkException if this Expected contains a success.
     */
    E&& unwrap_error()
    {
        if (!cont_.has_value())
        {
            throw UnwrapErrorIfOkException();
        }

        return std::move(cont_.value());
    }

    E& get_error()
    {
        if (!cont_.has_value())
        {
            throw UnwrapErrorIfOkException();
        }

        return cont_.value();
    }

    const E& get_error() const
    {
        if (!cont_.has_value())
        {
            throw UnwrapErrorIfOkException();
        }

        return cont_.value();
    }

    ~Expected() = default;

private:
    std::optional<E> cont_;
};
} // namespace seanerbus
