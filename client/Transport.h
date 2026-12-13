#pragma once

#include <memory>
#include <string>
#include <string_view>

namespace tee {

// Single-worker, synchronous, length-prefixed TLS stream. A failed I/O
// operation drops the stream; a subsequent Connect starts a fresh one.
class Transport {
public:
    Transport();
    ~Transport();
    Transport(const Transport &)=delete;
    Transport &operator=(const Transport &)=delete;

    bool Connect(const char *ip,int port);
    bool Send(std::string_view message);
    bool Receive(std::string &message);
    int Ping() const;

private:
    struct Stream;
    std::unique_ptr<Stream> stream;
};

} // namespace tee
