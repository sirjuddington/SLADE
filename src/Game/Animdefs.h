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
		SwitchGame    game;
		vector<Frame> on;
		string        on_sound;
		vector<Frame> off;
		string        off_sound;
		bool          quest = false;
	};

	struct Warp
	{
		AnimType type;
		bool     warp2        = false;
		double   speed        = -1.;
		bool     allow_decals = false;
	};

	struct AnimatedDoor
	{
		string         open_sound;
		string         close_sound;
		vector<string> frames;
		bool           allow_decals = false;
	};

	struct CameraCanvasTexture
	{
		int  width;
		int  height;
		int  fit_width     = -1;
		int  fit_height    = -1;
		bool world_panning = false;
	};

	struct FireTexture
	{
		int             tics;
		bool            allow_decals = false;
		vector<ColRGBA> colours;
	};

	Animdefs();
	~Animdefs();

	const std::map<string, Animation>&           animations() const { return animations_; }
	const std::map<string, Switch>&              switches() const { return switches_; }
	const std::map<string, Warp>&                warpTextures() const { return warp_; }
	const std::map<string, AnimatedDoor>&        animatedDoors() const { return animated_doors_; }
	const std::map<string, CameraCanvasTexture>& cameraTextures() const { return camera_textures_; }
	const std::map<string, CameraCanvasTexture>& canvasTextures() const { return canvas_textures_; }
	const std::map<string, FireTexture>&         fireTextures() const { return fire_textures_; }
	const vector<string>&                        noTrimTextures() const { return no_trim_; }

	bool readAnimdefs(const ArchiveEntry& entry, ParseIssueLog* issues = nullptr);
	bool readAnimated(const ArchiveEntry& entry);
	bool readSwitches(const ArchiveEntry& entry);

	void writeAnimdefs(ArchiveEntry& entry);
	void writeSwantbls(ArchiveEntry& entry);

	bool textureInUse(string_view name) const;

private:
	std::map<string, Animation>           animations_;
	std::map<string, Switch>              switches_;
	std::map<string, Warp>                warp_;
	std::map<string, AnimatedDoor>        animated_doors_;
	std::map<string, CameraCanvasTexture> camera_textures_;
	std::map<string, CameraCanvasTexture> canvas_textures_;
	std::map<string, FireTexture>         fire_textures_;
	vector<string>                        no_trim_;
	ParseIssueLog*                        issue_log_ = nullptr;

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
	void writeAnimations(string& output);
	void writeSwitches(string& output);
};
} // namespace slade::game
