#pragma once

#include <deque>
#include <string>
#include <string_view>

namespace tee {
struct App;
class Renderer;

struct Chat {
    bool open{};
    void Update(App &app,float dt);
    void Draw(Renderer &r);
    void Receive(int id,std::string_view hex,std::string name={});

private:
    struct Entry {
        int sender{};
        std::string text,name;
        float age{};
    };
    std::deque<Entry> history;
    std::string draft;
    int self{},scroll{};
};
} // namespace tee
