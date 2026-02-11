// #include "SDL3/SDL.h"

#include "fwd.hpp"
#include "renderer.cpp"
#include "input.cpp"
#include "transform.cpp"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_properties.h"
#include "SDL3/SDL_video.h"
#include "trigonometric.hpp"
#include "types.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <d3d10.h>
#include <d3d11.h>
#include <DirectXMath.h>
#include <d3d11sdklayers.h>
#include <dxgi.h>
#include <dxgi1_2.h>
#include <intsafe.h>
#include <stdio.h>
#include <stdlib.h>
#include <sysinfoapi.h>

void window_init(struct window *win, struct input *input)
{
	SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS);

	SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
	win->sdl_win = SDL_CreateWindow("d3d11", 800, 600, flags);
	win->width = 800;
	win->height = 600;
	win->should_close = false;

	input->sdl_keys = SDL_GetKeyboardState(NULL);
}

void window_resized(struct renderer *ren, struct window *win, uint32_t width, uint32_t height)
{
	win->width = width;
	win->height = height;

	ren->device_context->Flush();

	renderer_destroy_swapchain_resources(ren);

	if (FAILED(ren->swapchain->ResizeBuffers(0, width, height, DXGI_FORMAT::DXGI_FORMAT_B8G8R8A8_UNORM, 0))) {
		printf("D3D11::Failed to recreate swapchain buffers\n");
		return;
	}

	renderer_create_swapchain_resources(ren);
}

void poll_events(struct window *win, struct input *input, struct renderer *ren)
{
	SDL_Event event;

	input->actions[MOUSE_DELTA].composite = (vec2s){ 0.0f, 0.0f };

	while (SDL_PollEvent(&event)) {
		switch (event.type) {
		case SDL_EVENT_MOUSE_MOTION:
			input->actions[MOUSE_DELTA].composite = (vec2s){ event.motion.xrel, -event.motion.yrel };
		case SDL_EVENT_MOUSE_WHEEL:
			input->actions[MWHEEL].axis = event.wheel.y;
			break;
		case SDL_EVENT_WINDOW_RESIZED:
			window_resized(ren, win, event.window.data1, event.window.data2);
			break;
		case SDL_EVENT_QUIT:
			win->should_close = true;
		case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
			win->should_close = true;
			break;
		}

		// editor->process_event(&event);
	}
}

void update_editor_cam(struct editor *editor, struct window *win)
{
	struct input *input = editor->input;
	// struct window *win = editor->win;
	// struct scene *scene = editor->scene;

	if (input->actions[M1].state == STARTED) {
		SDL_SetWindowRelativeMouseMode(win->sdl_win, true);
	} else if (input->actions[M1].state == CANCELED) {
		SDL_SetWindowRelativeMouseMode(win->sdl_win, false);
	}

	if (input->actions[M1].state != CANCELED) {
		quat current_rot = editor->cam_entity->transform->localRotation;

		editor->cam_pitch -= input->actions[MOUSE_DELTA].composite.y * editor->sens;
		editor->cam_yaw -= input->actions[MOUSE_DELTA].composite.x * editor->sens;

		quat target_rot = quat(vec3(glm::radians(editor->cam_pitch), glm::radians(editor->cam_yaw), 0.0f));
		setRotation(editor->cam_entity->transform, target_rot);

		vec3 forward = getForward(editor->cam_entity->transform);
		vec3 right = getRight(editor->cam_entity->transform);

		vec3 move_dir = forward * input->actions[WASD].composite.y + right * -input->actions[WASD].composite.x;

		vec3 new_pos = editor->cam_entity->transform->localPosition +
			       move_dir * editor->move_speed * editor->delta_time;
		setPosition(editor->cam_entity->transform, new_pos);
	}
}

void update_time(struct editor *editor)
{
	float time = SDL_GetTicks() / 1000.0f;
	editor->delta_time = time - editor->current_time;
	editor->current_time = time;
}

void init_editor(struct editor *editor, struct input *input)
{
	editor->cam_entity = (struct Entity *)malloc(sizeof(struct Entity));
	editor->cam_entity->transform = (struct Transform *)malloc(sizeof(Transform));
	editor->cam_entity->camera = (struct Camera *)malloc(sizeof(Camera));
	setPosition(editor->cam_entity->transform, vec3(0.0f, 0.0f, -10.0f));
	setRotation(editor->cam_entity->transform, quat(0.0f, 0.0f, 0.0f, 1.0f));
	setScale(editor->cam_entity->transform, vec3(1.0f, 1.0f, 1.0f));
	editor->cam_entity->camera->farPlane = 1000.0f;
	editor->cam_entity->camera->nearPlane = 0.1f;
	editor->cam_entity->camera->fov = glm::radians(78.0f);
	editor->sens = 0.7f;
	editor->cam_pitch = 0.0f;
	editor->cam_yaw = 0.0f;
	editor->move_speed = 10.0f;
	editor->input = input;

	editor->cube = (struct Entity *)malloc(sizeof(struct Entity));
	editor->cube->transform = (struct Transform *)malloc(sizeof(struct Transform));
	setPosition(editor->cube->transform, vec3(0.0f, 0.0f, -10.0f));
	setRotation(editor->cube->transform, quat(0.0f, 0.0f, 0.0f, 1.0f));
	setScale(editor->cube->transform, vec3(1.0f, 1.0f, 1.0f));
}

void exit_program(struct renderer *ren)
{
	// ren->device_context->Flush();
	// ren->tex->srv.Reset();
	// ren->triangle_indices.Reset();
	// ren->triangle_verts.Reset();
	// ren->per_frame_buffer.Reset();
	// ren->per_object_buffer.Reset();
	// ren->raster_state.Reset();
	// ren->depth_state.Reset();
	// ren->depth_target.Reset();
	// ren->render_target.Reset();
	// ren->swapchain.Reset();
	// ren->dxgi_factory.Reset();
	// ren->device_context.Reset();
	ren->debug->ReportLiveDeviceObjects(D3D11_RLDO_FLAGS::D3D11_RLDO_DETAIL);
	ren->debug.Reset();
	ren->device.Reset();
	exit(0);
}
// typedef struct _SYSTEM_INFO {
//   union {
//     DWORD dwOemId;
//     struct {
//       WORD wProcessorArchitecture;
//       WORD wReserved;
//     } DUMMYSTRUCTNAME;
//   } DUMMYUNIONNAME;
//   DWORD     dwPageSize;
//   LPVOID    lpMinimumApplicationAddress;
//   LPVOID    lpMaximumApplicationAddress;
//   DWORD_PTR dwActiveProcessorMask;
//   DWORD     dwNumberOfProcessors;
//   DWORD     dwProcessorType;
//   DWORD     dwAllocationGranularity;
//   WORD      wProcessorLevel;
//   WORD      wProcessorRevision;
// } SYSTEM_INFO, *LPSYSTEM_INFO;
void log_system_info()
{
	SYSTEM_INFO info;
	GetSystemInfo(&info);
	printf("-------SYSTEM INFO-------\n");
	printf("OEM_ID: %lu\n", info.dwOemId);
	printf("Arch: %i\n", info.wProcessorArchitecture);
	printf("Page size: %lu\n", info.dwPageSize);
	printf("Min address: %p\n", info.lpMinimumApplicationAddress);
	printf("Max address: %p\n", info.lpMaximumApplicationAddress);
	printf("Num processors: %lu\n", info.dwNumberOfProcessors);
	printf("Processor type: %lu\n", info.dwProcessorType);
}

int main()
{
	struct window *win = (struct window *)malloc(sizeof(*win));
	struct input *input = (struct input *)malloc(sizeof(*input));
	struct editor *editor = (struct editor *)malloc(sizeof(*editor));
	struct renderer *ren = new renderer();

	memset(input, 0, sizeof(*input));
	window_init(win, input);
	if (!renderer_init(ren, win)) {
		exit_program(ren);
	}
	load_resources(ren);
	init_editor(editor, input);

	ren->tex = new texture();

	char tex_path[] = "../res/texture.jpg";
	load_image(tex_path, ren->tex, ren);

	log_system_info();

	while (!win->should_close) {
		poll_events(win, input, ren);
		update_time(editor);
		check_input(input);
		update_editor_cam(editor, win);
		update_cameras(editor);
		renderer_draw(ren, win, editor);
	}

	return 0;
}
