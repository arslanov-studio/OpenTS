// OpenTS handheld launcher.
//
// Runs before the game on a handheld, lets the player assign the gamepad, and writes the files the
// PortMaster script reads: opents.gptk (the gptokeyb layout) and launcher.env (environment variables
// for the game). Exit code 0 starts the game; 2 means the player chose Quit.
//
// Usage: OpenTSLauncher [game-folder] [--print-gptk | --write-only]

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr int ScreenWidth = 320;
constexpr int ScreenHeight = 240;

enum ScrollBits {
	SCROLL_DPAD = 1,
	SCROLL_LEFT = 2,
	SCROLL_RIGHT = 4,
};

enum Pointer {
	POINTER_LEFT,
	POINTER_RIGHT,
	POINTER_DPAD,
	POINTER_COUNT,
};

struct Action {
	std::string Label;
	std::string Key;
};

struct ButtonSlot {
	char const * Label;
	char const * Name;
	char const * Default;
};

// The names on the left are gptokeyb's own button names.
ButtonSlot const Slots[] = {
	{"A", "a", "mouse_left"},
	{"B", "b", "mouse_right"},
	{"X", "x", "s"},
	{"Y", "y", "g"},
	{"L1", "l1", "leftctrl"},
	{"R1", "r1", "leftshift"},
	{"L2", "l2", "x"},
	{"R2", "r2", "tab"},
	{"L3", "l3", ""},
	{"R3", "r3", ""},
	{"Start", "start", "enter"},
	{"Select", "back", "esc"},
};
constexpr int SlotCount = int(sizeof(Slots) / sizeof(Slots[0]));

struct CodePage {
	int Number;
	char const * Label;
};

CodePage const CodePages[] = {
	{1252, "Western (1252)"},
	{1251, "Cyrillic (1251)"},
	{1250, "Central Europe (1250)"},
	{1253, "Greek (1253)"},
	{1254, "Turkish (1254)"},
	{1257, "Baltic (1257)"},
};
constexpr int CodePageCount = int(sizeof(CodePages) / sizeof(CodePages[0]));

// The scroll choices offered, as combinations of ScrollBits.
int const ScrollChoices[] = {0, SCROLL_DPAD, SCROLL_LEFT, SCROLL_RIGHT, SCROLL_RIGHT | SCROLL_DPAD, SCROLL_LEFT | SCROLL_DPAD};
constexpr int ScrollChoiceCount = int(sizeof(ScrollChoices) / sizeof(ScrollChoices[0]));

std::vector<Action> Actions;

void Build_Actions(void)
{
	Actions = {
		{"None", ""},
		{"Left click", "mouse_left"},
		{"Right click", "mouse_right"},
		{"Slow pointer (hold)", "mouse_slow"},
		{"Enter", "enter"},
		{"Esc", "esc"},
		{"Space", "space"},
		{"Tab", "tab"},
		{"Backspace", "backspace"},
		{"Ctrl", "leftctrl"},
		{"Shift", "leftshift"},
		{"Alt", "leftalt"},
	};
	for (int number = 1; number <= 12; number++) {
		std::string name = "f" + std::to_string(number);
		Actions.push_back({"F" + std::to_string(number), name});
	}
	for (char digit = '0'; digit <= '9'; digit++) {
		Actions.push_back({std::string(1, digit), std::string(1, digit)});
	}
	for (char letter = 'a'; letter <= 'z'; letter++) {
		Actions.push_back({std::string(1, char(letter - 'a' + 'A')), std::string(1, letter)});
	}
}

int Action_Index(std::string const & key)
{
	for (int index = 0; index < int(Actions.size()); index++) {
		if (Actions[index].Key == key) {
			return index;
		}
	}
	return -1;
}

struct Resolution {
	int Width;
	int Height;
	char const * Label;
};

// The first entry is the default. The last entry leaves the size to SUN.INI.
// The menus and movies keep the 4:3 shape of the original game inside any of these.
Resolution const Resolutions[] = {
	{640, 480, "640x480"},
	{800, 600, "800x600"},
	{1024, 768, "1024x768"},
	{854, 480, "854x480"},
	{960, 540, "960x540"},
	{1280, 720, "1280x720"},
	{1366, 768, "1366x768"},
	{1920, 1080, "1920x1080"},
	{720, 720, "720x720"},
	{0, 0, "from SUN.INI"},
};
constexpr int ResolutionCount = int(sizeof(Resolutions) / sizeof(Resolutions[0]));

// The text stored in launcher.cfg, which stays valid when the list above grows.
std::string Resolution_Token(int index)
{
	return Resolutions[index].Width > 0 ? Resolutions[index].Label : "sun.ini";
}

struct Settings {
	int Buttons[SlotCount];
	int PointerSource = POINTER_LEFT;
	int Scroll = SCROLL_RIGHT | SCROLL_DPAD;
	int StickSpeed = 10;
	int DpadSpeed = 7;
	int DeadZone = 6000;
	int TextCodePage = 1252;
	int ResolutionIndex = 0;
	int Countdown = 2;

	Settings(void)
	{
		for (int slot = 0; slot < SlotCount; slot++) {
			Buttons[slot] = Action_Index(Slots[slot].Default);
		}
	}
};

// A pointer on a stick or the D-pad takes that input away from scrolling.
void Normalize(Settings & settings)
{
	settings.PointerSource = std::clamp(settings.PointerSource, 0, POINTER_COUNT - 1);
	int const taken = (settings.PointerSource == POINTER_LEFT) ? SCROLL_LEFT : (settings.PointerSource == POINTER_RIGHT) ? SCROLL_RIGHT : SCROLL_DPAD;
	settings.Scroll &= ~taken;
	settings.StickSpeed = std::clamp(settings.StickSpeed, 1, 40);
	settings.DpadSpeed = std::clamp(settings.DpadSpeed, 1, 40);
	settings.DeadZone = std::clamp(settings.DeadZone, 500, 16000);
	settings.Countdown = std::clamp(settings.Countdown, 0, 10);
	settings.ResolutionIndex = std::clamp(settings.ResolutionIndex, 0, ResolutionCount - 1);

	bool known = false;
	for (CodePage const & page : CodePages) {
		known = known || page.Number == settings.TextCodePage;
	}
	if (!known) {
		settings.TextCodePage = 1252;
	}
	for (int slot = 0; slot < SlotCount; slot++) {
		if (settings.Buttons[slot] < 0 || settings.Buttons[slot] >= int(Actions.size())) {
			settings.Buttons[slot] = 0;
		}
	}
}

int Scroll_Choice_Index(int scroll)
{
	for (int index = 0; index < ScrollChoiceCount; index++) {
		if (ScrollChoices[index] == scroll) {
			return index;
		}
	}
	return 0;
}

// Returns the next scroll choice in the direction given that the pointer leaves free.
int Step_Scroll(Settings const & settings, int direction)
{
	int index = Scroll_Choice_Index(settings.Scroll);
	for (int tries = 0; tries < ScrollChoiceCount; tries++) {
		index = (index + direction + ScrollChoiceCount) % ScrollChoiceCount;
		Settings probe = settings;
		probe.Scroll = ScrollChoices[index];
		Normalize(probe);
		if (probe.Scroll == ScrollChoices[index]) {
			return ScrollChoices[index];
		}
	}
	return 0;
}

std::string Scroll_Label(int scroll)
{
	if (scroll == 0) return "Off";
	std::string text;
	if (scroll & SCROLL_LEFT) text += "Left stick";
	if (scroll & SCROLL_RIGHT) text += "Right stick";
	if (scroll & SCROLL_DPAD) text += text.empty() ? "D-pad" : " + D-pad";
	return text;
}

char const * Pointer_Label(int source)
{
	switch (source) {
		case POINTER_LEFT:	return "Left stick";
		case POINTER_RIGHT:	return "Right stick";
		default:			return "D-pad";
	}
}

char const * Pointer_Name(int source)
{
	switch (source) {
		case POINTER_LEFT:	return "left";
		case POINTER_RIGHT:	return "right";
		default:			return "dpad";
	}
}

std::string Scroll_Name(int scroll)
{
	std::string text;
	if (scroll & SCROLL_LEFT) text += "left+";
	if (scroll & SCROLL_RIGHT) text += "right+";
	if (scroll & SCROLL_DPAD) text += "dpad+";
	if (text.empty()) return "off";
	text.pop_back();
	return text;
}

std::string Join(std::string const & folder, char const * name)
{
	if (folder.empty() || folder == ".") return name;
	return folder.back() == '/' ? folder + name : folder + "/" + name;
}

void Load(std::string const & folder, Settings & settings)
{
	std::ifstream file(Join(folder, "launcher.cfg"));
	std::string line;
	while (std::getline(file, line)) {
		size_t const equals = line.find('=');
		if (equals == std::string::npos || line[0] == '#') continue;
		std::string const key = line.substr(0, equals);
		std::string value = line.substr(equals + 1);
		while (!value.empty() && (value.back() == '\r' || value.back() == ' ')) value.pop_back();
		int const number = std::atoi(value.c_str());

		if (key == "pointer") {
			settings.PointerSource = (value == "right") ? POINTER_RIGHT : (value == "dpad") ? POINTER_DPAD : POINTER_LEFT;
		} else if (key == "scroll") {
			settings.Scroll = 0;
			std::stringstream parts(value);
			std::string part;
			while (std::getline(parts, part, '+')) {
				if (part == "left") settings.Scroll |= SCROLL_LEFT;
				if (part == "right") settings.Scroll |= SCROLL_RIGHT;
				if (part == "dpad") settings.Scroll |= SCROLL_DPAD;
			}
		} else if (key == "speed") {
			settings.StickSpeed = number;
		} else if (key == "dpad_speed") {
			settings.DpadSpeed = number;
		} else if (key == "deadzone") {
			settings.DeadZone = number;
		} else if (key == "codepage") {
			settings.TextCodePage = number;
		} else if (key == "size") {
			for (int entry = 0; entry < ResolutionCount; entry++) {
				if (value == Resolution_Token(entry)) settings.ResolutionIndex = entry;
			}
		} else if (key == "countdown") {
			settings.Countdown = number;
		} else if (key.rfind("button.", 0) == 0) {
			std::string const name = key.substr(7);
			for (int slot = 0; slot < SlotCount; slot++) {
				int const index = Action_Index(value);
				if (name == Slots[slot].Name && index >= 0) {
					settings.Buttons[slot] = index;
				}
			}
		}
	}
	Normalize(settings);
}

std::string Make_Config(Settings const & settings)
{
	std::ostringstream out;
	out << "# Written by OpenTSLauncher. Edit it there, or delete this file to restore the defaults.\n";
	out << "pointer=" << Pointer_Name(settings.PointerSource) << "\n";
	out << "scroll=" << Scroll_Name(settings.Scroll) << "\n";
	out << "speed=" << settings.StickSpeed << "\n";
	out << "dpad_speed=" << settings.DpadSpeed << "\n";
	out << "deadzone=" << settings.DeadZone << "\n";
	out << "codepage=" << settings.TextCodePage << "\n";
	out << "size=" << Resolution_Token(settings.ResolutionIndex) << "\n";
	out << "countdown=" << settings.Countdown << "\n";
	for (int slot = 0; slot < SlotCount; slot++) {
		out << "button." << Slots[slot].Name << "=" << Actions[settings.Buttons[slot]].Key << "\n";
	}
	return out.str();
}

void Arrow_Lines(std::ostringstream & out, std::string const & prefix, char const * up, char const * down, char const * left, char const * right)
{
	out << prefix << "up = " << up << "\n";
	out << prefix << "down = " << down << "\n";
	out << prefix << "left = " << left << "\n";
	out << prefix << "right = " << right << "\n";
}

std::string Make_Gptk(Settings const & settings)
{
	std::ostringstream out;
	out << "# Written by OpenTSLauncher; changes made here are lost the next time it saves.\n";
	out << "# Создано лаунчером OpenTS; ручные правки будут перезаписаны при следующем сохранении.\n\n";

	for (int slot = 0; slot < SlotCount; slot++) {
		std::string const & key = Actions[settings.Buttons[slot]].Key;
		if (!key.empty()) {
			out << Slots[slot].Name << " = " << key << "\n";
		}
	}
	out << "\n";

	struct Stick {
		int Source;
		int ScrollBit;
		char const * Prefix;
	};
	Stick const sticks[] = {{POINTER_LEFT, SCROLL_LEFT, "left_analog_"}, {POINTER_RIGHT, SCROLL_RIGHT, "right_analog_"}};
	for (Stick const & stick : sticks) {
		if (settings.PointerSource == stick.Source) {
			Arrow_Lines(out, stick.Prefix, "mouse_movement_up", "mouse_movement_down", "mouse_movement_left", "mouse_movement_right");
		} else if (settings.Scroll & stick.ScrollBit) {
			Arrow_Lines(out, stick.Prefix, "up", "down", "left", "right");
		}
	}

	// gptokeyb turns every D-pad binding off once the D-pad drives the pointer.
	if (settings.PointerSource == POINTER_DPAD) {
		Arrow_Lines(out, "", "mouse_movement_up", "mouse_movement_down", "mouse_movement_left", "mouse_movement_right");
		out << "dpad_mouse_step = " << settings.DpadSpeed << "\n";
	} else if (settings.Scroll & SCROLL_DPAD) {
		Arrow_Lines(out, "", "up", "down", "left", "right");
	}

	out << "\n";
	out << "deadzone_mode = scaled_radial\n";
	out << "deadzone = " << settings.DeadZone << "\n";
	out << "deadzone_scale = " << settings.StickSpeed << "\n";
	out << "deadzone_delay = 16\n";
	out << "mouse_slow_scale = 25\n";
	out << "mouse_scale = 24000\n";
	out << "mouse_delay = 16\n";
	return out.str();
}

bool Write_File(std::string const & path, std::string const & text)
{
	std::ofstream file(path, std::ios::binary | std::ios::trunc);
	file << text;
	return bool(file);
}

bool Save(std::string const & folder, Settings const & settings)
{
	std::string env = "export OPENTS_TEXT_CODEPAGE=" + std::to_string(settings.TextCodePage) + "\n";
	Resolution const & size = Resolutions[std::clamp(settings.ResolutionIndex, 0, ResolutionCount - 1)];
	if (size.Width > 0) {
		env += "export OPENTS_SCREEN_SIZE=" + std::to_string(size.Width) + "x" + std::to_string(size.Height) + "\n";
		env += "export OPENTS_STRETCH_MOVIES=1\n";
	}
	bool ok = Write_File(Join(folder, "launcher.cfg"), Make_Config(settings));
	ok = Write_File(Join(folder, "opents.gptk"), Make_Gptk(settings)) && ok;
	ok = Write_File(Join(folder, "launcher.env"), env) && ok;
	return ok;
}

// ---------------------------------------------------------------------------------------------

enum Nav {
	NAV_NONE,
	NAV_UP,
	NAV_DOWN,
	NAV_LEFT,
	NAV_RIGHT,
	NAV_OK,
	NAV_BACK,
	NAV_PLAY,
};

Nav Nav_From_Event(SDL_Event const & event)
{
	if (event.type == SDL_EVENT_KEY_DOWN) {
		switch (event.key.key) {
			case SDLK_UP:		return NAV_UP;
			case SDLK_DOWN:		return NAV_DOWN;
			case SDLK_LEFT:		return NAV_LEFT;
			case SDLK_RIGHT:	return NAV_RIGHT;
			case SDLK_RETURN:
			case SDLK_SPACE:	return NAV_OK;
			case SDLK_ESCAPE:
			case SDLK_BACKSPACE:	return NAV_BACK;
			case SDLK_P:		return NAV_PLAY;
			default:			return NAV_NONE;
		}
	}
	if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
		switch (event.gbutton.button) {
			case SDL_GAMEPAD_BUTTON_DPAD_UP:		return NAV_UP;
			case SDL_GAMEPAD_BUTTON_DPAD_DOWN:		return NAV_DOWN;
			case SDL_GAMEPAD_BUTTON_DPAD_LEFT:		return NAV_LEFT;
			case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:		return NAV_RIGHT;
			case SDL_GAMEPAD_BUTTON_SOUTH:			return NAV_OK;
			case SDL_GAMEPAD_BUTTON_EAST:			return NAV_BACK;
			case SDL_GAMEPAD_BUTTON_START:			return NAV_PLAY;
			default:								return NAV_NONE;
		}
	}
	return NAV_NONE;
}

bool Any_Press(SDL_Event const & event)
{
	return event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN;
}

struct Row {
	std::string Text;
	bool Value;	// A row whose value changes with left and right.
};

enum Page {
	PAGE_MAIN,
	PAGE_BUTTONS,
};

enum MainRow {
	ROW_PLAY,
	ROW_POINTER,
	ROW_SCROLL,
	ROW_SPEED,
	ROW_DEADZONE,
	ROW_BUTTONS,
	ROW_CODEPAGE,
	ROW_RESOLUTION,
	ROW_COUNTDOWN,
	ROW_RESET,
	ROW_QUIT,
	ROW_COUNT,
};

std::vector<Row> Build_Rows(Settings const & settings, Page page)
{
	std::vector<Row> rows;
	if (page == PAGE_BUTTONS) {
		for (int slot = 0; slot < SlotCount; slot++) {
			char line[96];
			std::snprintf(line, sizeof(line), "%-7s %s", Slots[slot].Label, Actions[settings.Buttons[slot]].Label.c_str());
			rows.push_back({line, true});
		}
		rows.push_back({"Back", false});
		return rows;
	}

	char line[96];
	rows.push_back({"Play", false});
	std::snprintf(line, sizeof(line), "Pointer       %s", Pointer_Label(settings.PointerSource));
	rows.push_back({line, true});
	std::snprintf(line, sizeof(line), "Map scroll    %s", Scroll_Label(settings.Scroll).c_str());
	rows.push_back({line, true});
	std::snprintf(line, sizeof(line), "Pointer speed %d", settings.PointerSource == POINTER_DPAD ? settings.DpadSpeed : settings.StickSpeed);
	rows.push_back({line, true});
	std::snprintf(line, sizeof(line), "Stick dead zone %d", settings.DeadZone);
	rows.push_back({line, true});
	rows.push_back({"Buttons...", false});
	std::string codepage = "Western (1252)";
	for (CodePage const & entry : CodePages) {
		if (entry.Number == settings.TextCodePage) codepage = entry.Label;
	}
	std::snprintf(line, sizeof(line), "Game text     %s", codepage.c_str());
	rows.push_back({line, true});
	std::snprintf(line, sizeof(line), "Game size     %s", Resolutions[settings.ResolutionIndex].Label);
	rows.push_back({line, true});
	std::snprintf(line, sizeof(line), "Start delay   %d s", settings.Countdown);
	rows.push_back({line, true});
	rows.push_back({"Restore defaults", false});
	rows.push_back({"Quit", false});
	return rows;
}

// Changes the value of the selected row; direction is -1 or +1.
void Change(Settings & settings, Page page, int row, int direction)
{
	if (page == PAGE_BUTTONS) {
		if (row < SlotCount) {
			int const count = int(Actions.size());
			settings.Buttons[row] = (settings.Buttons[row] + direction + count) % count;
		}
		return;
	}

	switch (row) {
		case ROW_POINTER:
			settings.PointerSource = (settings.PointerSource + direction + POINTER_COUNT) % POINTER_COUNT;
			Normalize(settings);
			break;

		case ROW_SCROLL:
			settings.Scroll = Step_Scroll(settings, direction);
			break;

		case ROW_SPEED:
			(settings.PointerSource == POINTER_DPAD ? settings.DpadSpeed : settings.StickSpeed) += direction;
			break;

		case ROW_DEADZONE:
			settings.DeadZone += direction * 500;
			break;

		case ROW_CODEPAGE: {
			int index = 0;
			for (int entry = 0; entry < CodePageCount; entry++) {
				if (CodePages[entry].Number == settings.TextCodePage) index = entry;
			}
			settings.TextCodePage = CodePages[(index + direction + CodePageCount) % CodePageCount].Number;
			break;
		}

		case ROW_RESOLUTION:
			settings.ResolutionIndex = (settings.ResolutionIndex + direction + ResolutionCount) % ResolutionCount;
			break;

		case ROW_COUNTDOWN:
			settings.Countdown += direction;
			break;

		default:
			break;
	}
	Normalize(settings);
}

void Text(SDL_Renderer * renderer, float x, float y, char const * text, Uint8 red, Uint8 green, Uint8 blue)
{
	SDL_SetRenderDrawColor(renderer, red, green, blue, 255);
	SDL_RenderDebugText(renderer, x, y, text);
}

void Draw_Splash(SDL_Renderer * renderer, int seconds_left)
{
	SDL_SetRenderDrawColor(renderer, 4, 16, 28, 255);
	SDL_RenderClear(renderer);
	Text(renderer, 100, 80, "OpenTS", 255, 160, 32);
	Text(renderer, 52, 110, "Press any button for settings", 160, 255, 80);
	char line[48];
	std::snprintf(line, sizeof(line), "Starting in %d", seconds_left);
	Text(renderer, 108, 140, line, 200, 200, 200);
	SDL_RenderPresent(renderer);
}

void Draw_Menu(SDL_Renderer * renderer, std::vector<Row> const & rows, int selected, Page page, bool saved)
{
	SDL_SetRenderDrawColor(renderer, 4, 16, 28, 255);
	SDL_RenderClear(renderer);
	Text(renderer, 8, 8, page == PAGE_MAIN ? "OpenTS settings" : "Button assignment", 255, 160, 32);

	float y = 28;
	for (int index = 0; index < int(rows.size()); index++) {
		bool const hot = index == selected;
		if (hot) {
			SDL_SetRenderDrawColor(renderer, 24, 88, 40, 255);
			SDL_FRect box = {4, y - 2, ScreenWidth - 8, 12};
			SDL_RenderFillRect(renderer, &box);
		}
		std::string line = (hot && rows[index].Value) ? "< " + rows[index].Text + " >" : "  " + rows[index].Text;
		Text(renderer, 8, y, line.c_str(), hot ? 255 : 170, hot ? 255 : 220, hot ? 255 : 170);
		y += 14;
	}

	Text(renderer, 8, ScreenHeight - 32, "Up/Down: select   Left/Right: change", 140, 160, 180);
	Text(renderer, 8, ScreenHeight - 20, "A: ok   B: back   Start: play", 140, 160, 180);
	if (saved) {
		Text(renderer, 8, ScreenHeight - 8, "Saved", 120, 220, 120);
	}
	SDL_RenderPresent(renderer);
}

int Run_Interface(std::string const & folder, Settings & settings)
{
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_EVENTS)) {
		std::fprintf(stderr, "Launcher: SDL did not start (%s); starting the game with the saved settings.\n", SDL_GetError());
		return 0;
	}

	SDL_Window * window = nullptr;
	SDL_Renderer * renderer = nullptr;
	if (!SDL_CreateWindowAndRenderer("OpenTS", 640, 480, SDL_WINDOW_FULLSCREEN, &window, &renderer)) {
		SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
		if (!SDL_CreateWindowAndRenderer("OpenTS", 640, 480, SDL_WINDOW_FULLSCREEN, &window, &renderer)) {
			std::fprintf(stderr, "Launcher: no window (%s); starting the game with the saved settings.\n", SDL_GetError());
			SDL_Quit();
			return 0;
		}
	}
	SDL_SetRenderLogicalPresentation(renderer, ScreenWidth, ScreenHeight, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
	SDL_HideCursor();

	std::vector<SDL_Gamepad *> pads;
	int result = 0;
	bool running = true;
	bool splash = true;
	bool saved = false;
	Page page = PAGE_MAIN;
	int selected = ROW_PLAY;
	Uint64 const begin = SDL_GetTicks();
	Uint64 const splash_length = settings.Countdown > 0 ? Uint64(settings.Countdown) * 1000 : 700;

	// A held direction repeats after a pause, since a gamepad sends one event per press.
	Nav held = NAV_NONE;
	Uint64 next_repeat = 0;

	while (running) {
		SDL_Event event;
		bool const waited = SDL_WaitEventTimeout(&event, 50);
		do {
			if (!waited) {
				break;
			}
			if (event.type == SDL_EVENT_QUIT) {
				result = 2;
				running = false;
				break;
			}
			if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
				if (SDL_Gamepad * pad = SDL_OpenGamepad(event.gdevice.which)) {
					pads.push_back(pad);
				}
			}
			if (event.type == SDL_EVENT_GAMEPAD_BUTTON_UP || event.type == SDL_EVENT_KEY_UP) {
				held = NAV_NONE;
			}

			if (splash) {
				if (Any_Press(event)) {
					splash = false;
				}
				continue;
			}

			Nav const nav = Nav_From_Event(event);
			if (nav == NAV_LEFT || nav == NAV_RIGHT || nav == NAV_UP || nav == NAV_DOWN) {
				held = nav;
				next_repeat = SDL_GetTicks() + 400;
			}
			if (nav == NAV_NONE) {
				continue;
			}
			saved = false;
			int const count = int(Build_Rows(settings, page).size());

			if (nav == NAV_PLAY) {
				result = 0;
				running = false;
			} else if (nav == NAV_UP) {
				selected = (selected + count - 1) % count;
			} else if (nav == NAV_DOWN) {
				selected = (selected + 1) % count;
			} else if (nav == NAV_LEFT || nav == NAV_RIGHT) {
				Change(settings, page, selected, nav == NAV_LEFT ? -1 : 1);
				saved = Save(folder, settings);
			} else if (nav == NAV_BACK) {
				if (page == PAGE_BUTTONS) {
					page = PAGE_MAIN;
					selected = ROW_BUTTONS;
				}
			} else if (nav == NAV_OK) {
				if (page == PAGE_BUTTONS) {
					if (selected == SlotCount) {
						page = PAGE_MAIN;
						selected = ROW_BUTTONS;
					} else {
						Change(settings, page, selected, 1);
						saved = Save(folder, settings);
					}
				} else if (selected == ROW_PLAY) {
					result = 0;
					running = false;
				} else if (selected == ROW_QUIT) {
					result = 2;
					running = false;
				} else if (selected == ROW_BUTTONS) {
					page = PAGE_BUTTONS;
					selected = 0;
				} else if (selected == ROW_RESET) {
					settings = Settings();
					Normalize(settings);
					saved = Save(folder, settings);
				} else {
					Change(settings, page, selected, 1);
					saved = Save(folder, settings);
				}
			}
		} while (waited && SDL_PollEvent(&event));

		Uint64 const now = SDL_GetTicks();
		if (!splash && held != NAV_NONE && now >= next_repeat) {
			int const count = int(Build_Rows(settings, page).size());
			next_repeat = now + 100;
			if (held == NAV_UP) {
				selected = (selected + count - 1) % count;
			} else if (held == NAV_DOWN) {
				selected = (selected + 1) % count;
			} else {
				Change(settings, page, selected, held == NAV_LEFT ? -1 : 1);
				saved = Save(folder, settings);
			}
		}

		if (!running) {
			break;
		}
		if (splash) {
			Uint64 const elapsed = now - begin;
			if (elapsed >= splash_length) {
				break;
			}
			Draw_Splash(renderer, int((splash_length - elapsed + 999) / 1000));
		} else {
			selected = std::min(selected, int(Build_Rows(settings, page).size()) - 1);
			Draw_Menu(renderer, Build_Rows(settings, page), selected, page, saved);
		}
	}

	for (SDL_Gamepad * pad : pads) {
		SDL_CloseGamepad(pad);
	}
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return result;
}

}

int main(int argc, char ** argv)
{
	Build_Actions();

	std::string folder = ".";
	bool print_only = false;
	bool write_only = false;
	for (int index = 1; index < argc; index++) {
		std::string const argument = argv[index];
		if (argument == "--print-gptk") {
			print_only = true;
		} else if (argument == "--write-only") {
			write_only = true;
		} else {
			folder = argument;
		}
	}

	Settings settings;
	Load(folder, settings);

	if (print_only) {
		std::fputs(Make_Gptk(settings).c_str(), stdout);
		return 0;
	}
	if (write_only) {
		return Save(folder, settings) ? 0 : 1;
	}

	Save(folder, settings);
	return Run_Interface(folder, settings);
}
