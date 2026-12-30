// SPDX-License-Identifier: GPL-3.0-or-later
// Included next to Handle_SDL_Event so polling and queued events see the same state.

int AndroidX = 320;
int AndroidY = 240;
SDL_MouseButtonFlags AndroidButtons = 0;


void Dispatch_Android_Input(unsigned char const * packet)
{
	static constexpr SDL_Scancode Keys[] = {
		SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN,
		SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_S, SDL_SCANCODE_G,
		SDL_SCANCODE_LCTRL, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_X, SDL_SCANCODE_TAB,
		SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN,
		SDL_SCANCODE_SPACE, SDL_SCANCODE_BACKSPACE
	};
	int const action = packet[0];
	bool const down = packet[1] != 0;
	SDL_Event event = {};
	if (action == 255) {
		event.type = SDL_EVENT_QUIT;
	} else if (action == 254) {
		event.type = down ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
	} else if (action == 0) {
		AndroidX = SDL_min(639, packet[2] | (packet[3] << 8));
		AndroidY = SDL_min(479, packet[4] | (packet[5] << 8));
		event.type = SDL_EVENT_MOUSE_MOTION;
		event.motion.x = (float)AndroidX;
		event.motion.y = (float)AndroidY;
		event.motion.state = AndroidButtons;
	} else if (action <= 2) {
		event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
		event.button.button = action == 1 ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT;
		auto mask = SDL_BUTTON_MASK(event.button.button);
		if (down) AndroidButtons |= mask;
		else AndroidButtons &= ~mask;
		event.button.down = down;
		event.button.clicks = 1;
		event.button.x = (float)AndroidX;
		event.button.y = (float)AndroidY;
	} else if (action < (int)SDL_arraysize(Keys)) {
		event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
		event.key.down = down;
		event.key.scancode = Keys[action];
		event.key.key = SDL_GetKeyFromScancode(Keys[action], SDL_KMOD_NONE, false);
	} else {
		return;
	}
	Handle_SDL_Event(event);
}


void Pump_Android_Input(void)
{
	static unsigned char packet[6];
	static int used = 0;
	static bool started = false;
	if (!started) {
		if (fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK) < 0) _exit(70);
		started = true;
	}
	for (int i = 0; i < 64; ++i) {
		auto n = read(STDIN_FILENO, packet + used, sizeof(packet) - used);
		if (n < 0 && (errno == EAGAIN || errno == EINTR)) return;
		if (n <= 0) _exit(0);
		used += (int)n;
		if (used == sizeof(packet)) {
			used = 0;
			Dispatch_Android_Input(packet);
		}
	}
}
