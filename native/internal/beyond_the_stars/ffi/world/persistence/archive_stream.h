#pragma once

#include <beyond_the_stars/native_api.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <istream>
#include <limits>
#include <ostream>
#include <streambuf>
#include <vector>

namespace beyond_the_stars::ffi_detail {
/// Borrowed memory avoids per-field host calls; callback mode consumes exactly requested bytes.
class ArchiveInputBuffer final : public std::streambuf {
public:
    explicit ArchiveInputBuffer(BtsNavigationReadStream input) : input_(input) {
        if (!input_.read && input_.data_size) {
            auto* begin = const_cast<char*>(reinterpret_cast<const char*>(input_.data));
            setg(begin, begin, begin + input_.data_size);
        }
    }

protected:
    std::streamsize xsgetn(char* output, std::streamsize size) override {
        if (!input_.read)
            return std::streambuf::xsgetn(output, size);
        std::streamsize copied{};
        if (gptr() != egptr() && size > 0) {
            output[copied++] = *gptr();
            gbump(1);
        }
        while (copied < size && !failed_) {
            uint64_t count{};
            const auto capacity = static_cast<uint64_t>(size - copied);
            if (input_.read(
                    input_.user_data, reinterpret_cast<uint8_t*>(output + copied), capacity, &count)
                    != BTS_NAVIGATION_SUCCESS
                || count > capacity) {
                failed_ = true;
                break;
            }
            if (count == 0)
                break;
            copied += static_cast<std::streamsize>(count);
        }
        return copied;
    }
    int_type underflow() override {
        if (gptr() != egptr())
            return traits_type::to_int_type(*gptr());
        if (!input_.read || xsgetn(&peek_, 1) != 1)
            return traits_type::eof();
        setg(&peek_, &peek_, &peek_ + 1);
        return traits_type::to_int_type(peek_);
    }

private:
    BtsNavigationReadStream input_;
    char peek_{};
    bool failed_{};
};
/// Batches primitive native writes into bounded callback buffers. finish() is explicit so stream
/// failures are reported before returning success, never hidden in a destructor.
class ArchiveOutputBuffer final : public std::streambuf {
public:
    explicit ArchiveOutputBuffer(BtsNavigationWriteStream output) : output_(output) {
        setp(bytes_.data(), bytes_.data() + bytes_.size());
    }
    bool finish() {
        return sync() == 0;
    }

protected:
    std::streamsize xsputn(const char* input, std::streamsize size) override {
        std::streamsize copied{};
        while (copied < size && !failed_) {
            if (pptr() == epptr() && sync() != 0)
                break;
            const auto count =
                std::min(size - copied, static_cast<std::streamsize>(epptr() - pptr()));
            std::memcpy(pptr(), input + copied, static_cast<std::size_t>(count));
            pbump(static_cast<int>(count));
            copied += count;
        }
        return copied;
    }
    int_type overflow(int_type value) override {
        if (sync() != 0)
            return traits_type::eof();
        if (!traits_type::eq_int_type(value, traits_type::eof())) {
            *pptr() = traits_type::to_char_type(value);
            pbump(1);
        }
        return traits_type::not_eof(value);
    }
    int sync() override {
        if (failed_)
            return -1;
        const auto size = static_cast<uint64_t>(pptr() - pbase());
        if (size
            && output_.write(output_.user_data, reinterpret_cast<const uint8_t*>(pbase()), size)
                   != BTS_NAVIGATION_SUCCESS) {
            failed_ = true;
            return -1;
        }
        setp(bytes_.data(), bytes_.data() + bytes_.size());
        return 0;
    }

private:
    BtsNavigationWriteStream output_;
    // Keep callback stack usage independent of the buffer capacity.
    std::vector<char> bytes_ = std::vector<char>(65536);
    bool failed_{};
};
} // namespace beyond_the_stars::ffi_detail
