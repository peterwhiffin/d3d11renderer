#include "types.h"

void check_input(struct input *input)
{
	float oldX = input->relativeCursorPosition.x;
	float oldY = input->relativeCursorPosition.y;

	SDL_GetMouseState(&input->relativeCursorPosition.x, &input->relativeCursorPosition.y);
	SDL_MouseButtonFlags mouseButtonFlags =
		SDL_GetGlobalMouseState(&input->cursorPosition.x, &input->cursorPosition.y);

	input->actions[MWHEEL].axis = 0.0f;
	input->actions[M0].pushed = mouseButtonFlags & SDL_BUTTON_LMASK;
	input->actions[M1].pushed = mouseButtonFlags & SDL_BUTTON_RMASK;
	input->actions[DEL].pushed = input->sdl_keys[SDL_SCANCODE_DELETE];
	input->actions[D].pushed = input->sdl_keys[SDL_SCANCODE_D];
	input->actions[F].pushed = input->sdl_keys[SDL_SCANCODE_F];
	input->actions[P].pushed = input->sdl_keys[SDL_SCANCODE_P];
	input->actions[L].pushed = input->sdl_keys[SDL_SCANCODE_L];
	input->actions[SPACE].pushed = input->sdl_keys[SDL_SCANCODE_SPACE];
	input->actions[LSHIFT].pushed = input->sdl_keys[SDL_SCANCODE_LSHIFT];
	input->actions[LCTRL].pushed = input->sdl_keys[SDL_SCANCODE_LCTRL];
	input->actions[WASD].composite =
		(vec2s){ (float)input->sdl_keys[SDL_SCANCODE_D] - input->sdl_keys[SDL_SCANCODE_A],
			 (float)input->sdl_keys[SDL_SCANCODE_W] - input->sdl_keys[SDL_SCANCODE_S] };
	input->actions[ARROWS].composite = (vec2s){
		(float)input->sdl_keys[SDL_SCANCODE_LEFT] - input->sdl_keys[SDL_SCANCODE_RIGHT],
		(float)input->sdl_keys[SDL_SCANCODE_DOWN] - input->sdl_keys[SDL_SCANCODE_UP],
	};

	for (int i = 0; i < ACTION_COUNT; i++) {
		struct key_action *action = &input->actions[i];

		switch (action->state) {
		case STARTED:
			action->state = action->pushed ? ACTIVE : CANCELED;
			break;
		case ACTIVE:
			if (!action->pushed)
				action->state = CANCELED;
			break;
		case CANCELED:
			if (action->pushed)
				action->state = STARTED;
			break;
		}
	}
}
