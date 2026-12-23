#pragma once

namespace slade
{
class TextureXList;
class ParseIssueLog;
struct ParseIssue;
class Tokenizer;
} // namespace slade

namespace slade::game
{
class Animdefs
{
public:
	struct Frame
	{
		string name;
		double tics_min = 1.;
		double tics_max = -1.;
		int    index    = -1;

		string asString() const { return index >= 0 ? std::to_string(index) : name; }
	};

	enum class AnimType
	{
		Texture,
		Flat
	};
	struct Animation
	{
		string        texture;
		AnimType      type;
		bool          optional     = false;
		bool          allow_decals = false;
		bool          oscillate    = false;
		bool          random       = false;
		vector<Frame> frames;
		bool          range = false;
	};

	enum class SwitchGame
	{
		DoomShareware = 1,
		DoomRegistered,
		Doom2,
		Heretic,
		Hexen,
		Strife,
		Any
	};
	struct Switch
	{
		string        texture;
		SwitchGame    game;
		vector<Frame> on;
		string        on_sound;
		vector<Frame> off;
		string        off_sound;
		bool          quest = false;
	};

	struct Warp
	{
		string   texture;
		AnimType type;
		bool     warp2        = false;
		double   speed        = -1.;
		bool     allow_decals = false;
	};

	struct AnimatedDoor
	{
		string         texture;
		string         open_sound;
		string         close_sound;
		vector<string> frames;
		bool           allow_decals = false;
	};

	struct CameraCanvasTexture
	{
		string texture;
		int    width;
		int    height;
		int    fit_width     = -1;
		int    fit_height    = -1;
		bool   world_panning = false;
	};

	struct FireTexture
	{
		string          texture;
		int             tics;
		bool            allow_decals = false;
		vector<ColRGBA> colours;
	};

	Animdefs();
	~Animdefs();

	const vector<Animation>&           animations() const { return animations_; }
	const vector<Switch>&              switches() const { return switches_; }
	const vector<Warp>&                warpTextures() const { return warp_; }
	const vector<AnimatedDoor>&        animatedDoors() const { return animated_doors_; }
	const vector<CameraCanvasTexture>& cameraTextures() const { return camera_textures_; }
	const vector<CameraCanvasTexture>& canvasTextures() const { return canvas_textures_; }
	const vector<FireTexture>&         fireTextures() const { return fire_textures_; }
	const vector<string>&              noTrimTextures() const { return no_trim_; }

	bool readAnimdefs(const ArchiveEntry& entry, ParseIssueLog* issues = nullptr);
	bool readAnimated(const ArchiveEntry& entry);
	bool readSwitches(const ArchiveEntry& entry);
	bool readSwantbls(const ArchiveEntry& entry);

	void writeAnimdefs(ArchiveEntry& entry) const;
	void writeAnimated(ArchiveEntry& entry) const;
	void writeSwitches(ArchiveEntry& entry) const;
	void writeSwantbls(ArchiveEntry& entry) const;

	bool textureInUse(string_view name) const;

private:
	vector<Animation>           animations_;
	vector<Switch>              switches_;
	vector<Warp>                warp_;
	vector<AnimatedDoor>        animated_doors_;
	vector<CameraCanvasTexture> camera_textures_;
	vector<CameraCanvasTexture> canvas_textures_;
	vector<FireTexture>         fire_textures_;
	vector<string>              no_trim_;
	ParseIssueLog*              issue_log_ = nullptr;

	// TEXTUREx
	std::map<ArchiveEntry*, unique_ptr<TextureXList>> texturex_;
	bool                                              texturex_loaded_ = false;
	void                                              loadTextureXLists();

	// ANIMDEFS Parsing
	void logWarning(string_view message) const;
	bool parseAnimation(Tokenizer& tz, const Archive* archive = nullptr);
	bool parseSwitch(Tokenizer& tz);
	bool parseWarp(Tokenizer& tz);
	bool parseAnimatedDoor(Tokenizer& tz, const Archive* archive = nullptr);
	bool parseCameraOrCanvasTexture(Tokenizer& tz);
	bool parseFireTexture(Tokenizer& tz);

	// ANIMDEFS Writing
	void writeAnimations(string& output) const;
	void writeSwitches(string& output) const;
};
} // namespace slade::game
