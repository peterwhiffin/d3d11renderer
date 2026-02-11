#pragma once
#include "SDL3/SDL.h"
#include "SDL3/SDL_video.h"
#include <DirectXMath.h>
#include <cstdint>
#include <d3d11.h>
#include <d3d11sdklayers.h>
#include <dxgi1_3.h>
#include <wrl.h>
#include <wrl/client.h>
#include <vector>
#include <iostream>
#include "ext/quaternion_geometric.hpp"
#include "geometric.hpp"
#include "glm.hpp"
#include "gtc/quaternion.hpp"

#define INVALID_ID 0xfffffff
typedef uint32_t u32;
typedef uint64_t u64;
typedef glm::ivec2 ivec2;
typedef glm::vec2 vec2;
typedef glm::vec3 vec3;
typedef glm::vec4 vec4;
typedef glm::quat quat;
typedef glm::mat4 mat4;
using Position = DirectX::XMFLOAT3;
using Color = DirectX::XMFLOAT3;
using Uv = DirectX::XMFLOAT2;
template <typename T> using ComPtr = Microsoft::WRL::ComPtr<T>;

typedef struct vec2s {
	union {
		struct {
			float x;
			float y;
		};

		float raw[2];
	};
} vec2s;

enum action_type { BUTTON, AXIS, COMPOSITE };

enum action_state { CANCELED = 0, STARTED, ACTIVE };

struct texture {
	ComPtr<ID3D11ShaderResourceView> srv;
};

struct key_action {
	enum action_type type;
	enum action_state state;
	union {
		vec2s composite;
		float axis;
		bool pushed;
	};
};

enum key_actions {
	MWHEEL = 0,
	MOUSE_DELTA,
	WASD,
	ARROWS,
	M0,
	M1,
	SPACE,
	LSHIFT,
	LCTRL,
	DEL,
	D,
	F,
	L,
	P,
	ESC,
	ACTION_COUNT
};

struct input {
	bool (*lock_mouse)(SDL_Window *, bool);
	const bool *sdl_keys;
	vec2s cursorPosition;
	vec2s relativeCursorPosition;
	struct key_action actions[ACTION_COUNT];
};

struct VertexPositionColorUv {
	Position position;
	Color color;
	Uv uv;
};

struct window {
	SDL_Window *sdl_win;
	uint32_t width;
	uint32_t height;
	bool should_close;
};

struct per_frame_constant_buffer {
	DirectX::XMFLOAT4X4 view_proj;
};

struct per_object_constant_buffer {
	DirectX::XMFLOAT4X4 model;
};

struct renderer {
	// template <typename T> using ComPtr = Microsoft::WRL::ComPtr<T>;
	ComPtr<ID3D11Device> device = nullptr;
	ComPtr<ID3D11DeviceContext> device_context = nullptr;
	ComPtr<ID3D11Debug> debug = nullptr;
	ComPtr<IDXGIFactory2> dxgi_factory = nullptr;
	ComPtr<IDXGISwapChain1> swapchain = nullptr;
	ComPtr<ID3D11RenderTargetView> render_target = nullptr;
	ComPtr<ID3D11DepthStencilView> depth_target = nullptr;
	ComPtr<ID3D11PixelShader> default_pixel_shader = nullptr;
	ComPtr<ID3D11VertexShader> default_vertex_shader = nullptr;
	ComPtr<ID3D11InputLayout> vertex_layout = nullptr;
	ComPtr<ID3D11Buffer> triangle_verts = nullptr;
	ComPtr<ID3D11Buffer> triangle_indices = nullptr;
	ComPtr<ID3D11Buffer> per_frame_buffer = nullptr;
	ComPtr<ID3D11Buffer> per_object_buffer = nullptr;
	ComPtr<ID3D11RasterizerState> raster_state = nullptr;
	ComPtr<ID3D11DepthStencilState> depth_state = nullptr;
	ComPtr<ID3D11SamplerState> sampler_state = nullptr;
	struct per_frame_constant_buffer per_frame_constant_buffer_data;
	struct per_object_constant_buffer per_object_constant_buffer_data;
	struct texture *tex = nullptr;
	float clear_color[4];
};

struct Entity;
struct Mesh;

struct Transform {
	u32 entityId;
	Entity *entity;
	vec3 localPosition;
	quat localRotation;
	quat worldRotation;
	vec3 localScale;
	mat4 worldTransform;
	u32 parentId;
	std::vector<u32> childIds;
};

struct Material {
	std::string path;
	vec4 color;
	struct texture *mainTex;
	// GLuint      shader;
	// Uniform*    uniforms;
	u32 size;
};

struct MeshRenderer {
	u32 entityId;
	Entity *entity;
	bool enabled;
	Mesh *mesh;
	Material *material;
};

struct PointLight {
	u32 entityId;
	Entity *entity;
	bool enabled;
	vec3 color;
	float brightness;
	float maxDistance;
};

struct Camera {
	u32 entityId;
	Entity *entity;
	bool enabled;
	float fov;
	float nearPlane;
	float farPlane;
	bool isPerspective;
	mat4 proj;
	mat4 view;
	mat4 viewProj;
};

struct Player {
	u32 entityId;
	u32 camId;
	Entity *entity;
	bool enabled;
	Camera *cam;
	float moveSpeed;
	float jumpStrength;
	float groundHeight;
	bool canJump;
};

// struct Rigidbody {
// 	u32 entityId;
// 	Entity *entity;
// 	bool enabled;
// 	b2BodyId bodyId;
// 	b2ShapeId shapeId;
// 	vec3 lastPos;
// 	quat lastRot;
// };

// struct RenderGroup {
// 	std::vector<SpriteRenderer *> sprites;
// 	std::vector<MeshRenderer *> meshes;
// 	std::vector<PointLight *> pointLights;
// };

struct Entity {
	uint32_t entityId;
	std::string name;
	bool enabled;
	Transform *transform;
	// SpriteRenderer *spriteRenderer;
	MeshRenderer *meshRenderer;
	// Rigidbody *rigidbody;
	PointLight *pointLight;
	Camera *camera;
	Player *player;
};

struct editor {
	struct input *input;
	float cam_pitch;
	float cam_yaw;
	float sens;
	float move_speed;
	float delta_time;
	float current_time;
	struct Entity *cam_entity;
	struct Entity *cube;
};
