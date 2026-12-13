#pragma once
#include <memory>
#include <string>
#include <string_view>
#include "Prediction.h"
#include "Vote.h"

namespace tee {
inline constexpr std::string_view RoomName="3d测试啦啦啦咯咯咯";
struct App;

class NetworkClient {
public:
    struct Session;
    ~NetworkClient();
    bool Connected() const { return id!=0; }
    bool Connecting() const { return link && id==0; }
    int Id() const { return id; }
    int Ping() const { return pingMs; }
    bool Udp() const { return udp; }
    uint32_t Ack() const { return lastAck; }
    std::string_view Status() const { return status; }
    void Connect();
    void Disconnect();
    void Command(std::string line);
    void Controls(App &app,bool blocked,int emote=-1);
    void Poll(App &app);
    void Predict(App &app,float dt);
    RemoteMotion motion;
private:
    std::shared_ptr<Session> link;
    Prediction prediction;
    uint32_t lastAck{};
    float extrapolated{};
    int id{};
    int pingMs{-1};
    bool udp{},social{};
    std::string status;
};

} // namespace tee
