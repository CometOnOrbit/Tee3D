#include "Game.h"
#include "assets/AssetPack.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace tee {
namespace {

constexpr float white[] = {1, 1, 1, 1};
constexpr float ink[] = {.085f, .145f, .225f, 1};
constexpr float sand[] = {.78f, .64f, .40f, 1};
constexpr float teams[][4] = {{.91f, .27f, .28f, 1}, {.22f, .51f, .94f, 1}};

struct Sight
{
    const char* cursor;
    const char* ammo;
    float ammoSize;
};

// Each projectile occupies a different fraction of its 64px sprite cell.
constexpr Sight sights[WeaponCount] = {
    {"weapon_hammer_cursor",  nullptr,                     0},
    {"weapon_gun_cursor",     "weapon_gun_projectile",     30},
    {"weapon_shotgun_cursor", "weapon_shotgun_projectile", 34},
    {"weapon_grenade_cursor", "weapon_grenade_projectile", 23},
    {"weapon_laser_cursor",   "weapon_laser_projectile",   27},
};

void Icon(Renderer& r, std::string_view name, float cx, float cy,
          float w, float h, const float color[4] = white)
{
    using namespace tee3d::assets;
    const Sprite* sprite = FindSprite(name);
    if(!sprite)
        return;
    const Texture& atlas = sprite->atlas == Atlas::Tee ? r.teeSkin : r.gameAtlas;
    if(!atlas.srv)
        return;
    const auto uv = Uv(*sprite, atlas.width, atlas.height);
    r.SpriteUI(atlas, cx - w * .5f, cy - h * .5f, w, h, uv[0], uv[1], uv[2], uv[3], color);
}

void Meters(App& app, float scale)
{
    const int hp = std::clamp(int(std::ceil(app.health)), 0, 10);
    const int ap = std::clamp(int(std::ceil(app.armor)), 0, 10);
    const Sight& sight = sights[app.weapon];
    const float step = std::round(30 * scale);
    const float y = std::round(27 * scale);
    constexpr float empty[] = {1, 1, 1, .83f};
    for(int i = 0; i < 10; ++i)
    {
        const float x = y + step * i;
        // Match the flat pickups in the world. Empty outlines have less
        // transparent padding, so compensate to keep the same silhouette.
        if(i < hp)
            Icon(app.r, "pickup_health", x, y, 35 * scale, 35 * scale);
        else
            Icon(app.r, "hud_health_empty", x, y, 28 * scale, 26 * scale, empty);
        if(i < ap)
            Icon(app.r, "pickup_armor", x, y + step, 35 * scale, 35 * scale);
        else
            Icon(app.r, "hud_armor_empty", x, y + step, 22 * scale, 26 * scale, empty);
        if(sight.ammo && i < app.ammo[app.weapon])
            Icon(app.r, sight.ammo, x, y + step * 2, sight.ammoSize * scale, sight.ammoSize * scale);
    }
    if(sight.ammo && app.ammo[app.weapon] == 0)
    {
        const float size = 24 * scale;
        Icon(app.r, sight.ammo, y, y + step * 2, size, size, empty);
        app.r.Label(y + step * .6f, y + step * 2 - size * .5f, size, "0", white, 1.5f * scale);
    }
}

// Use the team's actual skin and a single bold silhouette even at icon scale.
void Portrait(Renderer& r, float x, float y, float d, const float color[4], bool out = false)
{
    const float body = d * 1.56f;
    const float feet[] = {color[0] * .85f, color[1] * .79f, color[2] * .56f, 1};
    Icon(r, "tee_body_outline", x, y, body, body);
    Icon(r, "tee_body_fill", x, y, body, body, color);
    Icon(r, "tee_body_shadow", x, y, body, body);
    Icon(r, out ? "tee_eyes_pain" : "tee_eyes_normal",
         x + d * .135f, y - d * .06f, d, d * .5f);
    for(const float dx : {-.18f, .15f})
    {
        const float footX = x + dx * d;
        Icon(r, "tee_feet_outline", footX, y + d * .39f, d * .68f, d * .68f);
        Icon(r, "tee_feet_fill", footX, y + d * .39f, d * .68f, d * .68f, feet);
    }
}

void ScoreBadge(Renderer& r, int kills, float s)
{
    constexpr float glass[] = {.075f, .15f, .23f, .36f};
    const std::string score = std::to_string(kills);
    const float w = 68 * s + r.MeasureText(score, 36 * s);
    const float x = r.width - w - 17 * s;
    const float y = r.height - 63 * s;
    r.RoundRect(x, y, w, 46 * s, 14 * s, glass);
    Portrait(r, x + 26 * s, y + 21 * s, 31 * s, sand);
    r.Label(x + 52 * s, y + 5 * s, 36 * s, score, white, 1.65f * s);
}

void Standings(App& app, float s)
{
    constexpr float shadow[] = {.045f, .10f, .19f, .22f};
    constexpr float paper[] = {.96f, .98f, 1, .96f};
    constexpr float local[] = {1, .90f, .68f, 1};
    constexpr float active[] = {.08f, .48f, .36f, 1};
    constexpr float waiting[] = {.43f, .49f, .56f, 1};
    Renderer& r = app.r;
    const float w = 394 * s;
    const float h = (84 + 48 * float(app.bots.size())) * s;
    const float x = (r.width - w) * .5f, y = (r.height - h) * .5f;
    r.RoundRect(x, y + 5 * s, w, h, 20 * s, shadow);
    r.RoundRect(x, y, w, h, 20 * s, paper);
    r.RoundRect(x + 9 * s, y + 9 * s, w - 18 * s, 54 * s, 13 * s, local);

    auto value = [&](float cy, const std::string& text, const float color[4]) {
        const float size = 24 * s;
        r.Label(x + w - 23 * s - r.MeasureText(text, size), cy - size * .5f, size, text, color);
    };
    Portrait(r, x + 40 * s, y + 34 * s, 34 * s, sand);
    r.Label(x + 74 * s, y + 22 * s, 28 * s, "You", ink);
    value(y + 36 * s, std::to_string(app.kills) + (app.kills == 1 ? " frag" : " frags"), ink);
    for(size_t i = 0; i < app.bots.size(); ++i)
    {
        const Bot& bot = app.bots[i];
        const float cy = y + (93 + 48 * float(i)) * s;
        Portrait(r, x + 40 * s, cy - 1.5f * s, 29 * s, teams[bot.color & 1], !bot.alive);
        r.Label(x + 74 * s, cy - 12 * s, 24 * s, "Bot " + std::to_string(i + 1), ink);
        if(bot.alive)
            value(cy, "Ready", active);
        else
            value(cy, "Back in " + std::to_string(int(std::ceil(bot.respawn))) + "s", waiting);
    }
}

} // namespace

void App::DrawHUD()
{
    const float width = float(r.width), height = float(r.height);
    // Reference height is 900px. In tall windows protect the space between
    // the tenth heart and the clock; in small windows keep labels legible.
    const float s = std::min({std::max(height / 900, .72f), width / 760, height / 480});
    Meters(*this, s);

    const int elapsed = int(time);
    const std::string clock = std::to_string(elapsed / 60) + (elapsed % 60 < 10 ? ":0" : ":")
                              + std::to_string(elapsed % 60);
    r.Label(std::round((width - r.MeasureText(clock, 34 * s)) * .5f), 6 * s,
            34 * s, clock, white, 1.8f * s);

    if(scoreboard)
    {
        Standings(*this, s);
        return;
    }

    ScoreBadge(r, kills, s);
    const float hit = std::clamp(hitConfirm / .15f, 0.f, 1.f);
    const float diameter = (38 + 9 * hit) * s;
    const float tint[] = {1, 1 - .18f * hit, 1 - .60f * hit, 1};
    Icon(r, sights[weapon].cursor, width * .5f, height * .5f, diameter, diameter, tint);
    if(messageTime > 0 && !message.empty())
    {
        const float alpha = std::clamp(messageTime * 3.5f, 0.f, 1.f);
        const float text[] = {1, .97f, .86f, alpha};
        const float size = 25 * s;
        r.Label((width - r.MeasureText(message, size)) * .5f, height - (61 - 7 * alpha) * s,
                size, message, text, 1.7f * s);
    }
}

} // namespace tee
