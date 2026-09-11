// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/helpers/noexcept.hpp>

#include <optional>

extern "C"
{
#include <sys/epoll.h>
}

namespace seanerbus::helpers
{

/**
 * Helper class to interact with epoll safely.
 */
class Epoll
{
public:
    /**
     *
     * Create a new epoll instance.
     *
     * Returns an Expected either containing the Epoll instance or an error.
     */
    [[nodiscard]] static Expected<Epoll, Error> create_instance()
    {
        const int fd = epoll_create1(0);
        if (fd == -1)
        {
            return Unexpected(Error::from_errno());
        }

        return Epoll(fd);
    }

    /**
     * Adds a file descriptor to the epoll instance.
     *
     * @param fd The file descriptor to add
     * @param events The epoll events to listen for on this fd
     * @returns an Expected<void, Error> either signaling successs or an error
     */
    [[nodiscard]] Expected<void, Error>
    add_fd(int fd, int events) // NOLINT(readability-make-member-function-const)
    {
        struct epoll_event ev;

        ev.events = events;
        ev.data.fd = fd;
        if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &ev) == -1)
        {
            return Unexpected(Error::from_errno());
        }

        return {};
    }

    /**
     * Modifies the set of listened for events for an already registered file descriptor
     *
     * @param fd The file descriptor to modify
     * @param events The new set of epoll events to listen for
     * @returns Expected<void, Error> either signaling success or an error
     */
    [[nodiscard]] Expected<void, Error>
    modify_fd(int fd, int events) // NOLINT(readability-make-member-function-const)
    {

        struct epoll_event ev;

        ev.events = events;
        ev.data.fd = fd;
        if (epoll_ctl(epoll_fd_, EPOLL_CTL_MOD, fd, &ev) == -1)
        {
            return Unexpected(Error::from_errno());
        }

        return {};
    }

    [[nodiscard]] Expected<void, Error>
    delete_fd(int fd) // NOLINT(readability-make-member-function-const)
    {

        if (epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, fd, nullptr) == -1)
        {
            return Unexpected(Error::from_errno());
        }

        return {};
    }

    /**
     * Checks for file descriptors in the epoll instance with available events.
     *
     * Returns immediately if none are readable
     *
     * @returns An Expected<std::optional<struct epoll_event>, Error> that contains either an error,
     * if epoll_wait failed.
     */
    [[nodiscard]] Expected<std::optional<struct epoll_event>, Error>
    wait() // NOLINT(readability-make-member-function-const)
    {
        struct epoll_event ev;
        const int res = epoll_wait(epoll_fd_, &ev, 1, 0);

        if (res == -1)
        {
            return Unexpected(Error::from_errno());
        }
        if (res == 0)
        {
            return { std::optional<struct epoll_event>() };
        }
        return { ev };
    }

    [[nodiscard]] Expected<std::optional<struct epoll_event>, Error>
    wait_blocking() // NOLINT(readability-make-member-function-const)
    {
        while (true)
        {
            struct epoll_event ev;
            const int res = epoll_wait(epoll_fd_, &ev, 1, -1);

            if (res == -1)
            {
                if (errno == EINTR)
                {
                    continue;
                }
                return Unexpected(Error::from_errno());
            }
            if (res == 0)
            {
                return { std::optional<struct epoll_event>() };
            }
            return { ev };
        }
    }

    int epoll_fd() const
    {
        return epoll_fd_;
    }

private:
    Epoll(int epoll_fd) : epoll_fd_(epoll_fd)
    {
    }

    int epoll_fd_;
};
}; // namespace seanerbus::helpers
