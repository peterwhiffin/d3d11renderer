#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "ext/matrix_clip_space.hpp"
#include "ext/matrix_transform.hpp"
#include <DirectXMath.h>
#include <cstring>
#include <d3d11.h>
#include <d3dcommon.h>
#include <dxgiformat.h>
#include <intsafe.h>
#include "types.h"
#include "stdio.h"
#include <string>
#include <d3dcompiler.h>
#include "transform.h"

bool renderer_create_swapchain_resources(struct renderer *ren)
{
	ComPtr<ID3D11Texture2D> back_buffer = nullptr;

	if (FAILED(ren->swapchain->GetBuffer(0, IID_PPV_ARGS(&back_buffer)))) {
		printf("D3D11::Failed to get back buffer from swapchain\n");
		return false;
	}

	if (FAILED(ren->device->CreateRenderTargetView(back_buffer.Get(), nullptr, &ren->render_target))) {
		printf("D3D11::Failed to create RTV from back buffer\n");
		return false;
	}

	return true;
}

bool renderer_init(struct renderer *ren, struct window *win)
{
	ren->device.Reset();
	ren->clear_color[0] = 0.0f;
	ren->clear_color[1] = 0.1f;
	ren->clear_color[2] = 1.0f;
	ren->clear_color[3] = 1.0f;

	if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&ren->dxgi_factory)))) {
		printf("DXGI::Unable to create DXGIFactory\n");
		return false;
	}

	constexpr D3D_FEATURE_LEVEL device_feature_level = D3D_FEATURE_LEVEL::D3D_FEATURE_LEVEL_11_0;
	UINT device_flags = D3D11_CREATE_DEVICE_FLAG::D3D11_CREATE_DEVICE_DEBUG;

	if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE::D3D_DRIVER_TYPE_HARDWARE, nullptr, device_flags,
				     &device_feature_level, 1, D3D11_SDK_VERSION, &ren->device, nullptr,
				     &ren->device_context))) {
		printf("D3D11::Failed to create device and device context\n");
		return false;
	}

	if (FAILED(ren->device.As(&ren->debug))) {
		printf("D3D11::Failed to get debug layer from device\n");
		return false;
	}

	DXGI_SWAP_CHAIN_DESC1 swapchain_desc = {};
	swapchain_desc.Width = win->width;
	swapchain_desc.Height = win->height;
	swapchain_desc.Format = DXGI_FORMAT::DXGI_FORMAT_B8G8R8A8_UNORM;
	swapchain_desc.SampleDesc.Count = 1;
	swapchain_desc.SampleDesc.Quality = 0;
	swapchain_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapchain_desc.BufferCount = 2;
	swapchain_desc.SwapEffect = DXGI_SWAP_EFFECT::DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapchain_desc.Scaling = DXGI_SCALING::DXGI_SCALING_STRETCH;
	swapchain_desc.Flags = {};

	DXGI_SWAP_CHAIN_FULLSCREEN_DESC swapchain_fs_desc = {};
	swapchain_fs_desc.Windowed = true;

	SDL_PropertiesID props = SDL_GetWindowProperties(win->sdl_win);
	HWND hwnd = (HWND)SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);

	if (hwnd == nullptr) {
		printf("SDL::Failed to get hwnd\n");
		return false;
	}

	if (FAILED(ren->dxgi_factory->CreateSwapChainForHwnd(ren->device.Get(), hwnd, &swapchain_desc,
							     &swapchain_fs_desc, nullptr, &ren->swapchain))) {
		// printf("DXGI::Failed to create swapchain\n");
		// return false;
	}

	renderer_create_swapchain_resources(ren);

	D3D11_RASTERIZER_DESC raster_desc = {};
	ZeroMemory(&raster_desc, sizeof(D3D11_RASTERIZER_DESC));
	raster_desc.FillMode = D3D11_FILL_MODE::D3D11_FILL_SOLID;
	raster_desc.CullMode = D3D11_CULL_MODE::D3D11_CULL_BACK;
	raster_desc.FrontCounterClockwise = true;

	if (FAILED(ren->device->CreateRasterizerState(&raster_desc, ren->raster_state.GetAddressOf()))) {
		printf("D3D11::Failed to create rasterizer state\n");
	}

	ren->device_context->RSSetState(ren->raster_state.Get());

	D3D11_SAMPLER_DESC sampler_desc = {};
	sampler_desc.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
	sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;

	if (FAILED(ren->device->CreateSamplerState(&sampler_desc, &ren->sampler_state))) {
		printf("D3D11::Failed to create sampler state\n");
		return false;
	}

	D3D11_BUFFER_DESC desc{};
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_CONSTANT_BUFFER;
	desc.ByteWidth = sizeof(per_frame_constant_buffer);
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	ren->device->CreateBuffer(&desc, nullptr, &ren->per_frame_buffer);
	desc.ByteWidth = sizeof(per_object_constant_buffer);

	ren->device->CreateBuffer(&desc, nullptr, &ren->per_object_buffer);

	D3D11_TEXTURE2D_DESC texDesc{};
	texDesc.Height = win->height;
	texDesc.Width = win->width;
	texDesc.ArraySize = 1;
	texDesc.SampleDesc.Count = 1;
	texDesc.MipLevels = 1;
	texDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	texDesc.Format = DXGI_FORMAT_R32_TYPELESS;

	ID3D11Texture2D *texture = nullptr;

	ren->device->CreateTexture2D(&texDesc, nullptr, &texture);

	D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
	dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
	dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	ren->device->CreateDepthStencilView(texture, &dsvDesc, &ren->depth_target);

	texture->Release();

	D3D11_DEPTH_STENCIL_DESC depth_desc{};
	depth_desc.DepthEnable = true;
	depth_desc.DepthFunc = D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS;
	depth_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;

	ren->device->CreateDepthStencilState(&depth_desc, &ren->depth_state);

	return true;
}

void renderer_destroy_swapchain_resources(struct renderer *ren)
{
	ren->render_target.Reset();
}

void load_image(char *path, struct texture *tex, struct renderer *ren)
{
	int x, y, channels;
	stbi_uc *data = stbi_load(path, &x, &y, &channels, 4);

	if (!data) {
		printf("STBI::Failed to load image: %s\n", path);
		stbi_image_free(data);
		return;
	}

	D3D11_TEXTURE2D_DESC tex_desc = {};
	tex_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	tex_desc.Width = x;
	tex_desc.Height = y;
	tex_desc.ArraySize = 1;
	tex_desc.MipLevels = 1;
	tex_desc.SampleDesc.Count = 1;
	tex_desc.Usage = D3D11_USAGE_IMMUTABLE;
	tex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA tex_data = {};
	tex_data.pSysMem = data;
	tex_data.SysMemPitch = 4 * x;

	ComPtr<ID3D11Texture2D> tex_2d = nullptr;
	ren->device->CreateTexture2D(&tex_desc, &tex_data, tex_2d.GetAddressOf());

	D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
	srv_desc.Format = tex_desc.Format;
	srv_desc.Texture2D.MipLevels = tex_desc.MipLevels;
	srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	//last arg might need to be ren.tex.srv.get();
	ren->device->CreateShaderResourceView(tex_2d.Get(), &srv_desc, &ren->tex->srv);
	// ren->device->CreateShaderResourceView(tex_2d.Get(), &srv_desc, ren->tex->srv.GetAddressOf());
}

void renderer_draw(struct renderer *ren, struct window *win, struct editor *editor)
{
	D3D11_VIEWPORT vp = {};
	vp.TopLeftX = 0;
	vp.TopLeftY = 0;
	vp.Width = (float)win->width;
	vp.Height = (float)win->height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;

	// constexpr float clear_color[] = { 1.0f, 0.1f, 0.1f, 1.0f };
	constexpr UINT vertex_stride = sizeof(VertexPositionColorUv);
	constexpr UINT vertex_offset = 0;

	ren->device_context->ClearRenderTargetView(ren->render_target.Get(), ren->clear_color);
	ren->device_context->ClearDepthStencilView(ren->depth_target.Get(), D3D11_CLEAR_FLAG::D3D11_CLEAR_DEPTH, 1.0f,
						   0);
	ren->device_context->OMSetRenderTargets(1, ren->render_target.GetAddressOf(), ren->depth_target.Get());

	ren->device_context->IASetInputLayout(ren->vertex_layout.Get());
	ren->device_context->IASetVertexBuffers(0, 1, ren->triangle_verts.GetAddressOf(), &vertex_stride,
						&vertex_offset);
	ren->device_context->IASetIndexBuffer(ren->triangle_indices.Get(), DXGI_FORMAT::DXGI_FORMAT_R32_UINT, 0);

	ren->device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY::D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	ren->device_context->VSSetShader(ren->default_vertex_shader.Get(), nullptr, 0);
	ren->device_context->RSSetViewports(1, &vp);
	ren->device_context->RSSetState(ren->raster_state.Get());
	ren->device_context->OMSetDepthStencilState(ren->depth_state.Get(), 0);

	ren->device_context->PSSetShader(ren->default_pixel_shader.Get(), nullptr, 0);
	//who knows. is getaddressof correct?
	ren->device_context->PSSetShaderResources(0, 1, ren->tex->srv.GetAddressOf());
	ren->device_context->PSSetSamplers(0, 1, ren->sampler_state.GetAddressOf());

	ren->per_frame_constant_buffer_data.view_proj =
		DirectX::XMFLOAT4X4(&editor->cam_entity->camera->viewProj[0][0]);
	ren->per_object_constant_buffer_data.model =
		DirectX::XMFLOAT4X4(&editor->cube->transform->worldTransform[0][0]);

	D3D11_MAPPED_SUBRESOURCE mapped_resourece;
	ren->device_context->Map(ren->per_frame_buffer.Get(), 0, D3D11_MAP::D3D11_MAP_WRITE_DISCARD, 0,
				 &mapped_resourece);
	memcpy(mapped_resourece.pData, &ren->per_frame_constant_buffer_data, sizeof(struct per_frame_constant_buffer));
	ren->device_context->Unmap(ren->per_frame_buffer.Get(), 0);

	ren->device_context->Map(ren->per_object_buffer.Get(), 0, D3D11_MAP::D3D11_MAP_WRITE_DISCARD, 0,
				 &mapped_resourece);
	memcpy(mapped_resourece.pData, &ren->per_object_constant_buffer_data,
	       sizeof(struct per_object_constant_buffer));
	ren->device_context->Unmap(ren->per_object_buffer.Get(), 0);

	ID3D11Buffer *constant_buffers[2] = { ren->per_frame_buffer.Get(), ren->per_object_buffer.Get() };

	ren->device_context->VSSetConstantBuffers(0, 2, constant_buffers);

	ren->device_context->DrawIndexed(36, 0, 0);
	// ren->device_context->Draw(3, 0);
	ren->swapchain->Present(1, 0);
}

void update_cameras(struct editor *editor)
{
	struct Transform *t = editor->cam_entity->transform;
	struct Camera *cam = editor->cam_entity->camera;
	// cam->proj = glms_perspective(cam->fov, 800.0f / 600.0f, cam->near_plane, cam->far_plane);
	cam->proj = glm::perspective(cam->fov, 800.0f / 600.0f, cam->nearPlane, cam->farPlane);
	// cam->view = glms_lookat(cam->entity->transform->pos,
	// 			glms_vec3_add(cam->entity->transform->pos, get_forward(cam->entity->transform)),
	// 			get_up(cam->entity->transform));

	cam->view = glm::lookAt(t->localPosition, t->localPosition + getForward(t), getUp(t));
	// cam->viewProj = cam->view * cam->proj;
	cam->viewProj = cam->proj * cam->view;

	// cam->viewProj = glms_mat4_mul(cam->proj, cam->view);
}

bool compile_shader(std::wstring &filename, std::string &entry_point, std::string &profile,
		    ComPtr<ID3DBlob> &shader_blob)
{
	constexpr UINT compile_flags = D3DCOMPILE_ENABLE_STRICTNESS;

	ComPtr<ID3DBlob> temp_shader_blob = nullptr;
	ComPtr<ID3DBlob> error_blob = nullptr;

	if (FAILED(D3DCompileFromFile(filename.data(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, entry_point.data(),
				      profile.data(), compile_flags, 0, &temp_shader_blob, &error_blob))) {
		printf("D3D11::Failed to read shader from file\n");

		if (error_blob != nullptr) {
			printf("D3D11::ERROR::%s\n", (const char *)error_blob->GetBufferPointer());
		}

		return false;
	}

	shader_blob = std::move(temp_shader_blob);
	return true;
}

ComPtr<ID3D11VertexShader> create_vertex_shader(struct renderer *ren, std::wstring &filename,
						ComPtr<ID3DBlob> &vertex_shader_blob)
{
	std::string entry = "Main";
	std::string version = "vs_5_0";

	if (!compile_shader(filename, entry, version, vertex_shader_blob)) {
		return nullptr;
	}

	ComPtr<ID3D11VertexShader> vertex_shader;

	if (FAILED(ren->device->CreateVertexShader(vertex_shader_blob->GetBufferPointer(),
						   vertex_shader_blob->GetBufferSize(), nullptr, &vertex_shader))) {
		printf("D3D11::Failed to compile vertex shader\n");
		return nullptr;
	}

	return vertex_shader;
}

ComPtr<ID3D11PixelShader> create_pixel_shader(struct renderer *ren, std::wstring &filename)
{
	std::string entry = "Main";
	std::string version = "ps_5_0";
	ComPtr<ID3DBlob> pixel_shader_blob = nullptr;

	if (!compile_shader(filename, entry, version, pixel_shader_blob)) {
		return nullptr;
	}

	ComPtr<ID3D11PixelShader> pixel_shader;

	if (FAILED(ren->device->CreatePixelShader(pixel_shader_blob->GetBufferPointer(),
						  pixel_shader_blob->GetBufferSize(), nullptr, &pixel_shader))) {
		printf("D3D11::Failed to compile pixel shader\n");
		return nullptr;
	}

	return pixel_shader;
}

bool load_resources(struct renderer *ren)
{
	ComPtr<ID3DBlob> vertex_shader_blob = nullptr;
	std::wstring vert_path = L"../src/shaders/defaultvertex.hlsl";
	std::wstring pix_path = L"../src/shaders/defaultpixel.hlsl";

	ren->default_vertex_shader = create_vertex_shader(ren, vert_path, vertex_shader_blob);
	if (ren->default_vertex_shader == nullptr) {
		return false;
	}

	ren->default_pixel_shader = create_pixel_shader(ren, pix_path);
	if (ren->default_pixel_shader == nullptr) {
		return false;
	}

	// clang-format off
	constexpr D3D11_INPUT_ELEMENT_DESC vertex_input_layout_info[] = {
		{
			"POSITION",
			0,
			DXGI_FORMAT::DXGI_FORMAT_R32G32B32_FLOAT,
			0,
			offsetof(VertexPositionColorUv, position),
			D3D11_INPUT_CLASSIFICATION::D3D11_INPUT_PER_VERTEX_DATA,
			0
		},
		{
			"COLOR",
			0,
			DXGI_FORMAT::DXGI_FORMAT_R32G32B32_FLOAT,
			0,
			offsetof(VertexPositionColorUv, color),
			D3D11_INPUT_CLASSIFICATION::D3D11_INPUT_PER_VERTEX_DATA,
			0
		},
		{
			"TEXCOORD",
			0,
			DXGI_FORMAT::DXGI_FORMAT_R32G32_FLOAT,
			0,
			offsetof(VertexPositionColorUv, uv),
			D3D11_INPUT_CLASSIFICATION::D3D11_INPUT_PER_VERTEX_DATA,
			0
		}
	};
	// clang-format on

	if (FAILED(ren->device->CreateInputLayout(vertex_input_layout_info, _countof(vertex_input_layout_info),
						  vertex_shader_blob->GetBufferPointer(),
						  vertex_shader_blob->GetBufferSize(), &ren->vertex_layout))) {
		printf("D3D11::Failed to create default vertex input layout\n");
		return false;
	}

	// constexpr VertexPositionColorUv vertices[] = {
	// 	{ Position{ 0.0f, 0.5f, 0.0f }, Color{ 0.25f, 0.39f, 0.19f }, Uv{ 0.5f, 0.0f } },
	// 	{ Position{ 0.5f, -0.5f, 0.0f }, Color{ 0.44f, 0.75f, 0.35f }, Uv{ 1.0f, 1.0f } },
	// 	{ Position{ -0.5f, -0.5f, 0.0f }, Color{ 0.38f, 0.55f, 0.20f }, Uv{ 0.0f, 1.0f } },
	// };

	constexpr VertexPositionColorUv vertices[] = {
		//Front
		{ Position{ -0.5f, -0.5f, 0.5f }, Color{ 1.0f, 0.0f, 0.0f }, Uv{ 0.0f, 1.0f } },
		{ Position{ 0.5f, -0.5f, 0.5f }, Color{ 0.0f, 1.0f, 0.0f }, Uv{ 1.0f, 1.0f } },
		{ Position{ -0.5f, 0.5f, 0.5f }, Color{ 0.0f, 0.0f, 1.0f }, Uv{ 0.0f, 0.0f } },
		{ Position{ 0.5f, 0.5f, 0.5f }, Color{ 1.0f, 1.0f, 0.0f }, Uv{ 1.0f, 0.0f } },

		//Back
		{ Position{ -0.5f, -0.5f, -0.5f }, Color{ 0.0f, 1.0f, 1.0f }, Uv{ 0.0f, 1.0f } },
		{ Position{ 0.5f, -0.5f, -0.5f }, Color{ 1.0f, 0.0f, 1.0f }, Uv{ 1.0f, 1.0f } },
		{ Position{ -0.5f, 0.5f, -0.5f }, Color{ 0.0f, 0.0f, 0.0f }, Uv{ 0.0f, 0.0f } },
		{ Position{ 0.5f, 0.5f, -0.5f }, Color{ 1.0f, 1.0f, 1.0f }, Uv{ 1.0f, 0.0f } },
	};

	constexpr uint32_t indices[] = { //Top
					 7, 6, 2, 2, 3, 7,

					 //Bottom
					 0, 4, 5, 5, 1, 0,

					 //Left
					 0, 2, 6, 6, 4, 0,

					 //Right
					 7, 3, 1, 1, 5, 7,

					 //Front
					 3, 2, 0, 0, 1, 3,

					 //Back
					 4, 6, 7, 7, 5, 4
	};

	D3D11_BUFFER_DESC buffer_info = {};

	buffer_info.ByteWidth = sizeof(vertices);
	buffer_info.Usage = D3D11_USAGE::D3D11_USAGE_IMMUTABLE;
	buffer_info.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA resource_data = {};
	resource_data.pSysMem = vertices;

	if (FAILED(ren->device->CreateBuffer(&buffer_info, &resource_data, &ren->triangle_verts))) {
		printf("D3D11::Failed to create triangle vertex buffer\n");
		return false;
	}

	resource_data.pSysMem = indices;
	buffer_info.ByteWidth = sizeof(indices);
	buffer_info.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_INDEX_BUFFER;

	if (FAILED(ren->device->CreateBuffer(&buffer_info, &resource_data, &ren->triangle_indices))) {
		printf("D3D11::Failed to create triangle index buffer\n");
		return false;
	}

	return true;
}
