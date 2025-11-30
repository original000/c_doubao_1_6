#ifndef LOGSTREAM_H
#define LOGSTREAM_H

#include <string>
#include <cstring>
#include <cstdint>
#include <type_traits>

class LogStream {
public:
    static const int kSmallBuffer = 4000;
    static const int kLargeBuffer = 4000 * 1000;

    template<int SIZE>
    class FixedBuffer {
    public:
        FixedBuffer() : cur_(data_) {}
        ~FixedBuffer() = default;

        void append(const char* buf, size_t len) {
            if (available() > static_cast<int>(len)) {
                memcpy(cur_, buf, len);
                cur_ += len;
            }
        }

        const char* data() const { return data_; }
        int length() const { return static_cast<int>(cur_ - data_); }
        char* current() { return cur_; }
        int available() const { return static_cast<int>(end() - cur_); }
        void add(size_t len) { cur_ += len; }
        void reset() { cur_ = data_; }
        void bzero() { memset(data_, 0, sizeof data_); }

    private:
        const char* end() const { return data_ + sizeof data_; }
        char data_[SIZE];
        char* cur_;
    };

    using Buffer = FixedBuffer<kSmallBuffer>;

    LogStream& operator<<(bool v) {
        buffer_.append(v ? "1" : "0", 1);
        return *this;
    }

    LogStream& operator<<(short v) {
        *this << static_cast<int>(v);
        return *this;
    }

    LogStream& operator<<(unsigned short v) {
        *this << static_cast<unsigned int>(v);
        return *this;
    }

    LogStream& operator<<(int v) {
        formatInteger(v);
        return *this;
    }

    LogStream& operator<<(unsigned int v) {
        formatInteger(v);
        return *this;
    }

    LogStream& operator<<(long v) {
        formatInteger(v);
        return *this;
    }

    LogStream& operator<<(unsigned long v) {
        formatInteger(v);
        return *this;
    }

    LogStream& operator<<(long long v) {
        formatInteger(v);
        return *this;
    }

    LogStream& operator<<(unsigned long long v) {
        formatInteger(v);
        return *this;
    }

    LogStream& operator<<(float v) {
        *this << static_cast<double>(v);
        return *this;
    }

    LogStream& operator<<(double v) {
        char buf[32];
        snprintf(buf, sizeof buf, "%.12g", v);
        buffer_.append(buf, strlen(buf));
        return *this;
    }

    LogStream& operator<<(char v) {
        buffer_.append(&v, 1);
        return *this;
    }

    LogStream& operator<<(const char* str) {
        if (str) {
            buffer_.append(str, strlen(str));
        } else {
            buffer_.append("(null)", 6);
        }
        return *this;
    }

    LogStream& operator<<(const unsigned char* str) {
        return operator<<(reinterpret_cast<const char*>(str));
    }

    LogStream& operator<<(const std::string& str) {
        buffer_.append(str.c_str(), str.size());
        return *this;
    }

    void append(const char* data, int len) {
        buffer_.append(data, len);
    }

    const Buffer& buffer() const { return buffer_; }
    void resetBuffer() { buffer_.reset(); }

private:
    template<typename T>
    void formatInteger(T v) {
        char buf[32];
        snprintf(buf, sizeof buf, "%lld", static_cast<long long>(v));
        buffer_.append(buf, strlen(buf));
    }

    Buffer buffer_;
};

#endif // LOGSTREAM_H