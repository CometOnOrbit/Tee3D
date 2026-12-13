#include "Game.h"
#include "assets/AssetPack.h"

namespace tee {
namespace {
using namespace tee3d::assets;

const Sprite *TeeSprite(const char *name) { return FindSprite(name); }

void DrawSkinPart(Renderer &r, const Texture &atlas, const char *name, V3 center,
	float width, float height, const float tint[4], V3 right)
{
	const Sprite *sprite = TeeSprite(name);
	if(!sprite || !atlas.srv)
		return;
	const auto uv = Uv(*sprite, atlas.width, atlas.height);
	r.Sprite(atlas, center, width, height, uv[0], uv[1], uv[2], uv[3], tint, right);
}

const char *WeaponSpriteName(int weapon)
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
} // namespace

void App::DrawTee(V3 pos, float heading, const float *color, bool playerModel, bool showWeapon)
{
	if(playerModel && firstPerson)
		return;

	const float white[] = {1, 1, 1, 1};
	const V3 forward{std::sin(heading), 0, -std::cos(heading)};
	const V3 right{std::cos(heading), 0, std::sin(heading)};
	// Put the sprite plane's normal toward the Tee's facing direction. Its back
	// remains visible to the third-person camera, just like the back of the skin.
	const V3 faceRight = right * -1.0f;
	const float bob = playerModel && grounded ? std::sin(time * 12.0f) * .025f : 0.0f;
	const V3 root = pos + V3{0, bob, 0};
	const V3 body = root + V3{0, 1.06f, 0};
	const Texture &skin = r.teeSkin;

	// Default skin body: exact standard part silhouette, outline first, then
	// the team-tinted fill. Tiny depth offsets prevent coplanar sprite flicker.
	DrawSkinPart(r, skin, "tee_body_outline", body, 1.76f, 1.76f, white, faceRight);
	DrawSkinPart(r, skin, "tee_body_fill", body + forward * .008f, 1.72f, 1.72f, color, faceRight);

	// Standard feet and hands use the paired outline/fill source sprites from
	// default/standard. Mirrored placement creates the two classic little nubs.
	for(int side : {-1, 1})
	{
		const float x = float(side);
		V3 foot = root + right * (x * .39f) + V3{0, .30f, 0} + forward * .022f;
		DrawSkinPart(r, skin, "tee_feet_outline", foot, .62f, .52f, white, faceRight);
		DrawSkinPart(r, skin, "tee_feet_fill", foot + forward * .006f, .58f, .48f, color, faceRight);

		V3 hand = root + right * (x * .69f) + V3{0, .79f, 0} + forward * .040f;
		DrawSkinPart(r, skin, "tee_hands_outline", hand, .50f, .50f, white, faceRight);
		DrawSkinPart(r, skin, "tee_hands_fill", hand + forward * .006f, .46f, .46f, color, faceRight);
	}

	// The default normal eyes are their own source sprite, so they remain crisp
	// and un-tinted. They sit on the forward surface of the body.
	V3 eyes = body + forward * .895f + V3{0, .015f, 0};
	DrawSkinPart(r, skin, "tee_eyes_normal", eyes, .82f, .41f, white, faceRight);

	if(showWeapon)
		DrawWeapon(root, heading, weapon, color);
}

void App::DrawWeapon(V3 root, float heading, int w, const float *tint)
{
	const Sprite *sprite = TeeSprite(WeaponSpriteName(w));
	if(!sprite || !r.gameAtlas.srv)
		return;
	const auto uv = Uv(*sprite, r.gameAtlas.width, r.gameAtlas.height);

	// The authentic game-atlas weapon body is a side-on sprite. Keep it on a
	// camera-visible vertical plane and attach it at the Tee's right hand; the
	// actual firing direction remains the crosshair/aim vector in gameplay.
	const V3 teeRight{std::cos(heading), 0, std::sin(heading)};
	const V3 hand = root + teeRight * .61f + V3{0, .82f, 0};
	const V3 towardFront{std::sin(heading), 0, -std::cos(heading)};
	const V3 center = hand + towardFront * .02f;
	float width = .92f;
	float height = .42f;
	switch(w)
	{
	case Hammer: width = .86f; height = .64f; break;
	case Gun: width = .86f; height = .43f; break;
	case Shotgun: width = 1.08f; height = .27f; break;
	case Grenade: width = 1.02f; height = .30f; break;
	case Rifle: width = 1.04f; height = .45f; break;
	}
	const float white[] = {1, 1, 1, 1};
	(void)tint; // Vanilla weapon sprites are not team-tintable.
	r.Sprite(r.gameAtlas, center, width, height, uv[0], uv[1], uv[2], uv[3], white, r.cameraRight);
}
} // namespace tee
