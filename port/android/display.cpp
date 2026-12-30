// SPDX-License-Identifier: GPL-3.0-or-later
#include "bgfxbackend.h"
#include "ui/rml/rmlrender.h"
#include "ui/rml/rmlrendermath.h"
#include "ui/rml/rmltexture.h"

#include <SDL3/SDL.h>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <span>
#include <unistd.h>
#include <vector>


namespace
{
int Output = -1;
SDL_Surface * Display = nullptr;
SDL_Surface * Frame = nullptr;
SDL_Renderer * Renderer = nullptr;
bool Uploaded = false;
bool Pending = false;

struct Mesh
{
	std::vector<Rml::Vertex> Source;
	std::vector<SDL_Vertex> Vertices;
	std::vector<int> Indices;
};


// Reserve the original pipe before any logging can reach the bitmap reader.
__attribute__((constructor(101))) void Reserve_Output()
{
	Output = dup(STDOUT_FILENO);
	if (Output < 0 || dup2(STDERR_FILENO, STDOUT_FILENO) < 0) _exit(71);
}


float Channel(unsigned char c, unsigned char alpha)
{
	return(alpha ? (float)c / alpha : 0.0f);
}

}


bool Backend_Init(NativeWindow const &, int, int, BackendRenderer, bool)
{
	Display = SDL_CreateSurface(640, 480, SDL_PIXELFORMAT_RGB565);
	if (Display) Renderer = SDL_CreateSoftwareRenderer(Display);
	if (!Renderer) {
		std::fprintf(stderr, "Software renderer: %s\n", SDL_GetError());
		Backend_Shutdown();
		return(false);
	}
	return(true);
}


void Backend_Shutdown()
{
	if (Renderer) SDL_DestroyRenderer(Renderer);
	SDL_DestroySurface(Display);
	SDL_DestroySurface(Frame);
	Renderer = nullptr;
	Display = Frame = nullptr;
	Uploaded = Pending = false;
}


bool Backend_Set_Frame_Size(int width, int height)
{
	SDL_Surface * replacement = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGB565);
	if (!replacement) return(false);
	SDL_DestroySurface(Frame);
	Frame = replacement;
	Uploaded = false;
	return(true);
}


bool Backend_Present(void const * pixels, int pitch, int x, int y, int w, int h, BackendScaleMode)
{
	if (!Frame || !Display) return(false);
	if (pixels) {
		if (pitch < Frame->w * 2) return(false);
		for (int row = 0; row < Frame->h; ++row) {
			std::memcpy((char *)Frame->pixels + row * Frame->pitch, (char const *)pixels + row * pitch, Frame->w * 2);
		}
		Uploaded = true;
	}
	if (!Uploaded) return(false);
	SDL_Rect dest = {x, y, w, h};
	SDL_SetSurfaceClipRect(Display, nullptr);
	if (x || y || w != 640 || h != 480) SDL_FillSurfaceRect(Display, nullptr, 0);
	Pending = SDL_BlitSurfaceScaled(Frame, nullptr, Display, &dest, SDL_SCALEMODE_NEAREST);
	return(Pending);
}


void Backend_End_Frame()
{
	if (!Pending) return;
	Pending = false;
	SDL_FlushRenderer(Renderer);
	if (Display->pitch != 1280) _exit(72);
	char const * data = (char const *)Display->pixels;
	int left = 640 * 480 * 2;
	while (left) {
		auto n = write(Output, data, left);
		if (n < 0 && errno == EINTR) continue;
		if (n <= 0) _exit(0);
		data += n;
		left -= (int)n;
	}
}


void Backend_On_Resize(int, int) {}
bool Backend_Frame_Is_Point_Sampled() { return(true); }
char const * Backend_Renderer_Name() { return("Android RGB565"); }
bool Backend_Renderer_Is_Null() { return(false); }


void Backend_Build_Ortho_Projection(float * result, int w, int h)
{
	float const matrix[16] = {2.0f/w,0,0,0, 0,-2.0f/h,0,0, 0,0,1,0, -1,1,0,1};
	std::memcpy(result, matrix, sizeof(matrix));
}


UIRmlBgfxRenderClass::UIRmlBgfxRenderClass() :
	IsReady(false), ViewX(0), ViewY(0), ViewWidth(640), ViewHeight(480),
	ScissorEnabled(false), Scissor(Rml::Rectanglei::MakeInvalid()), TransformEnabled(false)
{
}


void UIRmlBgfxRenderClass::Report(char const * message) { std::fprintf(stderr, "UI: %s\n", message); }
bool UIRmlBgfxRenderClass::Init() { IsReady = Renderer != nullptr; return(IsReady); }
void UIRmlBgfxRenderClass::Shutdown() { IsReady = false; }
int UIRmlBgfxRenderClass::Texture_Limit() const { return(4096); }
void UIRmlBgfxRenderClass::Log_Resource_Counts(char const *) const {}
void UIRmlBgfxRenderClass::Begin_Dev_Frame(int, int, int, int) {}
void UIRmlBgfxRenderClass::Render_ImGui(ImDrawData *) {}
void UIRmlBgfxRenderClass::Destroy_ImGui_Textures() {}
void UIRmlBgfxRenderClass::EnableClipMask(bool) {}
void UIRmlBgfxRenderClass::RenderToClipMask(Rml::ClipMaskOperation, Rml::CompiledGeometryHandle, Rml::Vector2f) {}


void UIRmlBgfxRenderClass::Begin_Frame(int x, int y, int width, int height)
{
	Statistics.DrawCalls = 0;
	TransformEnabled = ScissorEnabled = false;
	SDL_Rect view = {x, y, width, height};
	SDL_SetRenderViewport(Renderer, &view);
	SDL_SetRenderClipRect(Renderer, nullptr);
	SDL_SetRenderDrawBlendMode(Renderer, SDL_BLENDMODE_BLEND);
}


Rml::CompiledGeometryHandle UIRmlBgfxRenderClass::CompileGeometry(Rml::Span<const Rml::Vertex> vertices, Rml::Span<const int> indices)
{
	if (vertices.size() == 0 || indices.size() == 0 || vertices.size() > 1048576 || indices.size() > 3145728
		|| !UI_Render_Index_Range(std::span<int const>(indices.data(), indices.size()), vertices.size())) return(0);
	auto * mesh = new Mesh;
	mesh->Source.assign(vertices.begin(), vertices.end());
	mesh->Indices.assign(indices.begin(), indices.end());
	mesh->Vertices.resize(vertices.size());
	for (size_t i = 0; i < vertices.size(); ++i) {
		auto const & v = vertices[i];
		auto const & c = v.colour;
		mesh->Vertices[i].color = {Channel(c.red, c.alpha), Channel(c.green, c.alpha), Channel(c.blue, c.alpha), c.alpha / 255.0f};
		mesh->Vertices[i].tex_coord = {v.tex_coord.x, v.tex_coord.y};
	}
	return(reinterpret_cast<Rml::CompiledGeometryHandle>(mesh));
}


void UIRmlBgfxRenderClass::RenderGeometry(Rml::CompiledGeometryHandle handle, Rml::Vector2f offset, Rml::TextureHandle texture)
{
	auto * mesh = reinterpret_cast<Mesh *>(handle);
	if (!mesh || !IsReady) return;
	SDL_Rect rect = {};
	if (ScissorEnabled) {
		if (!Scissor.Valid()) return;
		rect = {Scissor.Left(), Scissor.Top(), Scissor.Width(), Scissor.Height()};
	}
	SDL_SetRenderClipRect(Renderer, ScissorEnabled ? &rect : nullptr);
	for (size_t i = 0; i < mesh->Source.size(); ++i) {
		auto p = mesh->Source[i].position + offset;
		if (TransformEnabled) {
			float const x = Transform[0]*p.x + Transform[4]*p.y + Transform[12];
			float const y = Transform[1]*p.x + Transform[5]*p.y + Transform[13];
			p = Rml::Vector2f(x, y);
		}
		if (!std::isfinite(p.x) || !std::isfinite(p.y)) return;
		mesh->Vertices[i].position = {p.x, p.y};
	}
	if (SDL_RenderGeometry(Renderer, reinterpret_cast<SDL_Texture *>(texture), mesh->Vertices.data(),
			(int)mesh->Vertices.size(), mesh->Indices.data(), (int)mesh->Indices.size())) ++Statistics.DrawCalls;
}


void UIRmlBgfxRenderClass::ReleaseGeometry(Rml::CompiledGeometryHandle handle)
{
	delete reinterpret_cast<Mesh *>(handle);
}


Rml::TextureHandle UIRmlBgfxRenderClass::LoadTexture(Rml::Vector2i & size, Rml::String const & source)
{
	std::vector<unsigned char> data;
	auto result = UI_Load_Image(source.c_str(), data, size.x, size.y, true);
	if (result == UI_IMAGE_MISSING) {
		size = Rml::Vector2i(1, 1);
		data.assign(4, 0);
	} else if (result != UI_IMAGE_LOADED) {
		return(0);
	}
	return(GenerateTexture(Rml::Span<const Rml::byte>(data.data(), data.size()), size));
}


Rml::TextureHandle UIRmlBgfxRenderClass::GenerateTexture(Rml::Span<const Rml::byte> source, Rml::Vector2i size)
{
	if (!Renderer || size.x < 1 || size.y < 1 || size.x > Texture_Limit() || size.y > Texture_Limit()
		|| source.size() != (size_t)size.x * size.y * 4) return(0);
	auto * texture = SDL_CreateTexture(Renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, size.x, size.y);
	if (!texture) return(0);
	std::vector<unsigned char> rgba(source.begin(), source.end());
	for (size_t i = 0; i < rgba.size(); i += 4) {
		int const alpha = rgba[i+3];
		if (alpha > 0 && alpha < 255) {
			for (int c = 0; c < 3; ++c) rgba[i+c] = (unsigned char)SDL_min(255, rgba[i+c] * 255 / alpha);
		}
	}
	if (!SDL_UpdateTexture(texture, nullptr, rgba.data(), size.x * 4) || !SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND)) {
		SDL_DestroyTexture(texture);
		return(0);
	}
	return(reinterpret_cast<Rml::TextureHandle>(texture));
}


void UIRmlBgfxRenderClass::ReleaseTexture(Rml::TextureHandle handle)
{
	if (handle) SDL_DestroyTexture(reinterpret_cast<SDL_Texture *>(handle));
}


void UIRmlBgfxRenderClass::EnableScissorRegion(bool enable) { ScissorEnabled = enable; }
void UIRmlBgfxRenderClass::SetScissorRegion(Rml::Rectanglei region) { Scissor = region; }


void UIRmlBgfxRenderClass::SetTransform(Rml::Matrix4f const * transform)
{
	TransformEnabled = transform != nullptr;
	if (transform) std::memcpy(Transform, transform->data(), sizeof(Transform));
}
