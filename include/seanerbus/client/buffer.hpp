// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <stdexcept>
#include <vector>

#include <cstddef>
#include <cstdlib>
#include <cstring>

#ifndef MAX_BUFFER_SIZE
/**
 * The Maximum size of buffers. To prevent unbounded growth of it.
 */
#define MAX_BUFFER_SIZE 1024ULL * 1024 * 1024
#endif

namespace seanerbus
{
namespace client
{

/**
 * A contiguous sliding window buffer.
 *
 * This is used as a scratchpad for not-yet-completely read or written messages.
 *
 * As unbounded queueing is an error in distributed systems, the size of
 * Buffer is limited by MAX_BUFFER_SIZE, which can be set at compile time.
 */
class Buffer
{
public:
    /**
     * Creates a new Buffer.
     */
    Buffer()
    {
        buffer_ = reinterpret_cast<std::byte*>(malloc(1024));
    }

    Buffer(Buffer&) = delete;
    Buffer(Buffer&&) = delete;

    Buffer& operator=(Buffer&) = delete;
    Buffer& operator=(Buffer&&) = delete;

    /**
     *
     * Checks if the buffer is empty.
     */
    bool is_empty() const
    {
        return cursor_ == 0;
    }

    /**
     *
     * Advances the buffer by bytes bytes.
     *
     * This is useful in conjunction with read() or write().
     *
     * After reading the bytes into the buffer.
     *
     * res = read(fd, buffer.end(), buffer.remaining_capacity());
     *
     * buffer.advance(res)
     *
     * This function grows the buffer if the buffer is advanced by more bytes than
     * there is remaining capacity.
     *
     */
    void advance(size_t bytes)
    {
        while (bytes >= remaining_capacity())
        {
            grow();
        }
        cursor_ += bytes;
    }

    /**
     * Start of the buffer.
     */
    std::byte* start()
    {
        return buffer_;
    }

    /**
     * End of the buffer. This is the end of the used space in the buffer, not the overall
     * buffer size. (which includes unused space).
     *
     * If the buffer is correctly used start()-end() will contain valid data.
     */
    std::byte* end()
    {
        return buffer_ + cursor_;
    }

    /**
     * Overall size of the buffer, used and unused space.
     */
    size_t size()
    {
        return buffer_size_;
    }

    /**
     * Remaining free capacity in the Buffer until it has to be grown again.
     */
    size_t remaining_capacity()
    {
        return buffer_size_ - cursor_;
    }

    /**
     *
     * Nummer of bytes in the used part of the buffer (e.g. end()-start())
     */
    size_t available_bytes()
    {
        return cursor_;
    }

    /**
     * Consumes the vector to_ingest, adding its content at the end of the buffer.
     *
     * @param to_ingest Vector to e ingested into the Buffer.
     */
    void ingest(const std::vector<std::byte>& to_ingest)
    {
        while (to_ingest.size() > remaining_capacity())
        {
            grow();
        }

        memcpy(buffer_, to_ingest.data(), to_ingest.size());

        advance(to_ingest.size());
    }

    /**
     * Consumes an amount of bytes. This tells the buffer that we have done everything we have neede
     * to do with  the bytes bytes at the beginning of the buffer and that they are now free to be
     * reused.
     */
    void consume(size_t bytes)
    {
        if (bytes > cursor_)
        {
            throw std::runtime_error("Can not consume more bytes than are in the buffer!");
        }
        memmove(buffer_, buffer_ + bytes, cursor_ - bytes);
        cursor_ = cursor_ - bytes;
    }

    /**
     * Grows the buffer.
     *
     * The buffer is always grown by a power of two, so that we are not lost in miniscule
     * allocations.
     *
     * The buffer can only grow until MAX_BUFFER_SIZE, per default one MiB.
     */
    void grow()
    {
        buffer_ = reinterpret_cast<std::byte*>(realloc(buffer_, buffer_size_ * 2));

        if (buffer_size_ >= MAX_BUFFER_SIZE)
        {
            throw std::runtime_error("Buffer too large");
        }
        buffer_size_ = buffer_size_ * 2;
    }

    ~Buffer()
    {
        if (buffer_ != nullptr)
        {
            free(buffer_);
            buffer_ = nullptr;
        }
    }

private:
    std::byte* buffer_ = nullptr;
    size_t cursor_ = 0;
    size_t buffer_size_ = 1024;
};
} // namespace client
} // namespace seanerbus
