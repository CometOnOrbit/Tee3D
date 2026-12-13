#include "Game.h"
#include "assets/AssetPack.h"
#include <string>

namespace tee {
namespace {
using namespace tee3d::assets;

const Sprite *HudSprite(const char *name) { return FindSprite(name); }

void DrawHudSprite(Renderer &r, const char *name, float x, float y, float w, float h,
	const float color[4])
{
	const Sprite *sprite = HudSprite(name);
	if(!sprite || !r.gameAtlas.srv)
		return;
	const auto uv = Uv(*sprite, r.gameAtlas.width, r.gameAtlas.height);
	r.SpriteUI(r.gameAtlas, x, y, w, h, uv[0], uv[1], uv[2], uv[3], color);
}

const char *WeaponHudSprite(int weapon)
{
	switch(weapon)
	{
	case Hammer: return "weapon_hammer_body";
	case Gun: return "weapon_gun_body";
	case Shotgun: return "weapon_shotgun_body";
	case Grenade: return "weapon_grenade_body";
	case Rifle: return "weapon_laser_body";
	default: return "weapon_gun_body";
	}
}

const char *WeaponCursorSprite(int weapon)
{
	switch(weapon)
	{
	case Hammer: return "weapon_hammer_cursor";
	case Gun: return "weapon_gun_cursor";
	case Shotgun: return "weapon_shotgun_cursor";
	case Grenade: return "weapon_grenade_cursor";
	case Rifle: return "weapon_laser_cursor";
	default: return "weapon_gun_cursor";
	}
}
} // namespace

void App::DrawHUD()
{
	const float white[] = {1, 1, 1, 1};
	const float cyan[] = {.25f, .88f, .98f, 1};
	const float muted[] = {.72f, .82f, .87f, 1};
	const float orange[] = {1, .76f, .32f, 1};

	// Vanilla-inspired compact HUD: health/armor icons at top-left, score at
	// top-right, weapon inventory along the bottom. Flat translucent backing is
	// deliberately subtle so the arena remains the focus.
	const float leftW = 250.0f;
	const float rightW = 170.0f;
	const float weaponW = 66.0f;
	const float weaponGap = 5.0f;
	const float stripW = weaponW * WeaponCount + weaponGap * (WeaponCount - 1);
	const float stripX = float(r.width) - stripW - 18.0f;
	const float stripY = float(r.height) - 88.0f;

	r.Rect(16, 16, leftW, 103, .015f, .035f, .05f, .72f);
	r.Rect(float(r.width) - rightW - 16, 16, rightW, 42, .015f, .035f, .05f, .72f);
	for(int i = 0; i < WeaponCount; ++i)
	{
		const float x = stripX + float(i) * (weaponW + weaponGap);
		const bool selected = i == weapon;
		r.Rect(x, stripY, weaponW, 70, selected ? .08f : .015f,
			selected ? .20f : .035f, selected ? .24f : .05f,
			selected ? .92f : .76f);
		if(selected)
			r.Rect(x, stripY, weaponW, 3, cyan[0], cyan[1], cyan[2], 1);
	}
	if(scoreboard)
	{
		const float cx = float(r.width) * .5f - 215.0f;
		const float cy = float(r.height) * .5f - 126.0f;
		r.Rect(cx, cy, 430, 252, .015f, .03f, .045f, .94f);
	}
	// Flush only panel geometry first, so the textured atlas icons sit above it.
	r.FlushUI();

	// Teeworlds' original hearts, armor shields and per-weapon aim cursor come
	// straight from the original game atlas. Health/armor are integer points.
	const int hp = std::clamp(int(std::ceil(health)), 0, 10);
	const int ap = std::clamp(int(std::ceil(armor)), 0, 10);
	for(int i = 0; i < 10; ++i)
	{
		DrawHudSprite(r, i < hp ? "hud_health_full" : "hud_health_empty",
			22.0f + float(i) * 22.0f, 21.0f, 19.0f, 19.0f, white);
		DrawHudSprite(r, i < ap ? "hud_armor_full" : "hud_armor_empty",
			22.0f + float(i) * 22.0f, 47.0f, 19.0f, 19.0f, white);
	}

	for(int i = 0; i < WeaponCount; ++i)
	{
		const float x = stripX + float(i) * (weaponW + weaponGap);
		const float iconW = i == Shotgun || i == Grenade || i == Rifle ? 48.0f : 42.0f;
		const float iconH = i == Hammer ? 31.0f : (i == Shotgun ? 14.0f : 21.0f);
		DrawHudSprite(r, WeaponHudSprite(i), x + (weaponW - iconW) * .5f,
			stripY + 12.0f + (31.0f - iconH) * .5f, iconW, iconH, white);
	}
	DrawHudSprite(r, WeaponCursorSprite(weapon), float(r.width) * .5f - 13.0f,
		float(r.height) * .5f - 13.0f, 26.0f, 26.0f, white);

	// Labels and small values are layered after icons. Keep the type treatment
	// intentionally simple, matching the original game's sparse overlay.
	r.Text(20, 83, .88f, "HEALTH  " + std::to_string(hp), .96f, .50f, .43f);
	r.Text(20, 98, .88f, "ARMOR   " + std::to_string(ap), .47f, .72f, .98f);
	r.Text(float(r.width) - rightW - 4, 30, 1.1f,
		"FRAGS  " + std::to_string(kills), orange[0], orange[1], orange[2]);

	for(int i = 0; i < WeaponCount; ++i)
	{
		const float x = stripX + float(i) * (weaponW + weaponGap);
		const bool selected = i == weapon;
		const float alpha = owns[i] ? 1.0f : .52f;
		r.Text(x + 5, stripY + 4, .82f, std::to_string(i + 1), muted[0], muted[1], muted[2]);
		const std::string count = ammo[i] < 0 ? "INF" : (owns[i] ? std::to_string(ammo[i]) : "--");
		r.Text(x + 22, stripY + 52, .92f, count,
			selected ? cyan[0] : white[0], selected ? cyan[1] : white[1], selected ? cyan[2] : white[2]);
		if(alpha < 1.0f)
			r.Text(x + 2, stripY + 48, .72f, "LOCK", .58f, .64f, .68f);
	}

	r.Text(20, float(r.height) - 42, .88f, "WASD MOVE   SPACE JUMP   F5 VIEW", muted[0], muted[1], muted[2]);
	r.Text(stripX - 132, stripY + 22, .88f, WeaponName(Weapon(weapon)), muted[0], muted[1], muted[2]);
	if(messageTime > 0)
	{
		const float w = float(message.size()) * 8.0f + 32.0f;
		const float x = float(r.width) * .5f - w * .5f;
		r.Rect(x, float(r.height) - 130.0f, w, 30, .015f, .035f, .05f, .82f);
		r.Text(x + 16.0f, float(r.height) - 121.0f, 1.0f, message,
			orange[0], orange[1], orange[2]);
	}
	if(firstPerson)
	{
		r.Text(20, 119, .82f, "FIRST PERSON", cyan[0], cyan[1], cyan[2]);
	}
	if(scoreboard)
	{
		const float cx = float(r.width) * .5f - 215.0f;
		const float cy = float(r.height) * .5f - 126.0f;
		r.Text(cx + 24, cy + 18, 1.5f, "TEE ARENA", cyan[0], cyan[1], cyan[2]);
		r.Text(cx + 24, cy + 52, 1.0f, "PLAYER", muted[0], muted[1], muted[2]);
		r.Text(cx + 326, cy + 52, 1.0f, "FRAGS", muted[0], muted[1], muted[2]);
		r.Text(cx + 24, cy + 76, 1.1f, "YOU", orange[0], orange[1], orange[2]);
		r.Text(cx + 326, cy + 76, 1.1f, std::to_string(kills), orange[0], orange[1], orange[2]);
		for(int i = 0; i < int(bots.size()); ++i)
		{
			const float row = cy + 108.0f + float(i) * 25.0f;
			r.Text(cx + 24, row, .95f, "BOT " + std::to_string(i + 1), muted[0], muted[1], muted[2]);
			r.Text(cx + 326, row, .95f, bots[i].alive ? "ALIVE" : "OUT",
				bots[i].alive ? .38f : .94f, bots[i].alive ? .9f : .55f, .45f);
		}
	}
}
} // namespace tee

