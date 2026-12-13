#pragma once
#include "Controller.h"
#include "Realtime.h"
#include <netinet/in.h>
#include <memory>

namespace tee {

// Calls are serialized by the room lock. No blocking I/O on the simulation thread.
class DatagramRoom {
    struct Lane {
        wire::Datagram cipher;
        wire::History history;
        sockaddr_in peer{};
        uint32_t ack{},reliable{},barrier{},lastInput{};
        uint64_t heard{},progress{};
    };
    std::array<std::unique_ptr<Lane>,Room::MaxUsers+1> peers{};
    int fd{-1};
    bool Send(int id,Lane &lane,std::string_view message);
public:
    bool Bind(sockaddr_in address);
    std::string Offer(int id);
    void Leave(int id);
    void Read(Controller &room,uint64_t frame);
    std::string Snapshot(int id,Controller &room,uint64_t frame);
};
} // namespace tee
