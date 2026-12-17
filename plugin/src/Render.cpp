// Procedural Combat Scars - per-draw scars for the Lighting shader (texture slot t122)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The scars are painted on the main thread's side into a deferred context (BakeCore.h); the render thread runs that list once, with its
// own state put back after. Then, after BSLightingShader::SetupGeometry has set a draw up, a skin with scars gets its three textures in
// t122 to t124; every other draw gets the slots emptied, so the shader reads 0 there and does nothing. t121 is Procedural Armor Destruction's.
#include "Render.h"

#include "FernCore.h"
#include "NoiseCore.h"
#include "Settings.h"
#include "ShaderHook.h"

#include <fstream>
#include <future>
#include <mutex>

namespace PCS::Render
{
	namespace
	{
		std::atomic<std::shared_ptr<const Snapshot>> g_snapshot;

		using Bake::ComPtr;
		Bake::Painter                          g_painter;
		ComPtr<ID3D11DeviceContext>            g_aside;  // deferred: what is to be painted
		std::mutex                             g_lock;
		std::vector<ComPtr<ID3D11CommandList>> g_due;
		std::atomic<bool>                      g_some{ false };
		std::atomic<int>                       g_painted{ 0 };
		bool                                   g_d3dFailed = false;
		bool                      g_bound = false;  // render thread only

		std::atomic<std::uint64_t> g_markedDraws{ 0 }, g_allDraws{ 0 };
		// 0.9.25 (UBE bodies unseen, 16/12): every half minute, for each skin with scars, how many of its draws got the scars (0: its draws
		// do not come here, or not as that geometry). Render thread only
		std::unordered_map<const RE::BSGeometry*, std::uint32_t> g_drawnBy;
		std::chrono::steady_clock::time_point                    g_lastTold{};
		void (*g_refreshTask)() = nullptr;
		std::chrono::steady_clock::time_point g_lastRefresh{};

		std::future<Noise::Textures> g_noise;  // worked out aside while the game starts
		std::future<Fern::Texture>   g_fern;
		ID3D11ShaderResourceView*    g_noiseViews[3]{};

		bool MakeFern(ID3D11Device* a_device, const Fern::Texture& a_t, ID3D11ShaderResourceView** o_view)
		{
			D3D11_TEXTURE2D_DESC d{};
			d.Width = d.Height = Fern::kSide;
			d.MipLevels = Fern::kMips;
			d.ArraySize = 1;
			d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			d.SampleDesc.Count = 1;
			d.Usage = D3D11_USAGE_IMMUTABLE;
			d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			D3D11_SUBRESOURCE_DATA s[Fern::kMips]{};
			for (int m = 0; m < Fern::kMips; ++m)
				s[m] = { a_t.level[m].data(), static_cast<UINT>(Fern::kSide >> m) * 4, 0 };
			ID3D11Texture2D* t = nullptr;
			if (FAILED(a_device->CreateTexture2D(&d, s, &t)))
				return false;
			const bool ok = SUCCEEDED(a_device->CreateShaderResourceView(t, nullptr, o_view));
			t->Release();
			return ok;
		}

		bool MakeTexture(ID3D11Device* a_device, const std::vector<std::uint16_t>& a_data, UINT a_ways, DXGI_FORMAT a_format, ID3D11ShaderResourceView** o_view)
		{
			D3D11_TEXTURE3D_DESC d{};
			d.Width = d.Height = d.Depth = Noise::kTexels;
			d.MipLevels = 1;
			d.Format = a_format;
			d.Usage = D3D11_USAGE_IMMUTABLE;
			d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			const UINT             row = Noise::kTexels * a_ways * 2;
			D3D11_SUBRESOURCE_DATA s{ a_data.data(), row, row * Noise::kTexels };
			ID3D11Texture3D*       t = nullptr;
			if (FAILED(a_device->CreateTexture3D(&d, &s, &t)))
				return false;
			const bool ok = SUCCEEDED(a_device->CreateShaderResourceView(t, nullptr, o_view));
			t->Release();
			return ok;
		}

		std::vector<char> File(const char* a_name)
		{
			std::ifstream in(std::string("Data\\Shaders\\PCS\\") + a_name, std::ios::binary);
			return std::vector<char>(std::istreambuf_iterator<char>(in), {});
		}

		// main thread: all that painting needs. The noise is worked out aside, a second or two after the start
		bool Ready()
		{
			if (g_painter.Ok())
				return true;
			if (g_d3dFailed || !g_noise.valid() || g_noise.wait_for(0s) != std::future_status::ready || !g_fern.valid() || g_fern.wait_for(0s) != std::future_status::ready)
				return false;
			auto device = reinterpret_cast<ID3D11Device*>(RE::BSGraphics::Renderer::GetDevice());
			if (!device)
				return false;
			const auto  t = g_noise.get();
			const auto  vs = File("Bake_vs.cso"), ps = File("Bake_ps.cso"), sl = File("Bake_slope.cso");
			const char* why = "ok";
			if (vs.empty() || ps.empty() || sl.empty())
				why = "FAILED: Data\\Shaders\\PCS\\Bake_*.cso not found";
			else if (!MakeTexture(device, t.noise, 2, DXGI_FORMAT_R16G16_UNORM, &g_noiseViews[0]) || !MakeTexture(device, t.points, 4, DXGI_FORMAT_R16G16B16A16_UNORM, &g_noiseViews[1]) || !MakeFern(device, g_fern.get(), &g_noiseViews[2]))
				why = "FAILED: no noise";
			else if (FAILED(device->CreateDeferredContext(0, &g_aside)))
				why = "FAILED: no deferred context";
			else if (!g_painter.Start(device, vs.data(), vs.size(), ps.data(), ps.size(), sl.data(), sl.size(), { g_noiseViews[0], g_noiseViews[1], g_noiseViews[2] }))
				why = "FAILED: the painting shader";
			g_d3dFailed = !g_painter.Ok();
			logger::info("render: painter {}", why);
			return !g_d3dFailed;
		}

		ID3D11DeviceContext* Context()
		{
			auto rd = RE::BSGraphics::Renderer::GetRendererDataSingleton();
			return rd ? reinterpret_cast<ID3D11DeviceContext*>(rd->context) : nullptr;
		}

		struct SetupGeometryHook
		{
			static void thunk(RE::BSShader* a_this, RE::BSRenderPass* a_pass, std::uint32_t a_flags)
			{
				func(a_this, a_pass, a_flags);

				const auto now = std::chrono::steady_clock::now();
				if (now - g_lastRefresh > 1s) {
					g_lastRefresh = now;
					if (g_refreshTask)
						if (auto tasks = SKSE::GetTaskInterface())
							tasks->AddTask(g_refreshTask);
				}

				auto ctx = Context();
				if (!ctx)
					return;
				if (g_some.load(std::memory_order_acquire)) {  // freshly painted skins: once
					std::vector<ComPtr<ID3D11CommandList>> due;
					{
						std::scoped_lock l(g_lock);
						due.swap(g_due);
						g_some.store(false, std::memory_order_release);
					}
					for (auto& list : due)
						ctx->ExecuteCommandList(list.Get(), TRUE);
				}
				g_allDraws.fetch_add(1, std::memory_order_relaxed);
				if (now - g_lastTold > 30s) {
					g_lastTold = now;
					if (auto snap = g_snapshot.load(std::memory_order_acquire); snap && !snap->map.empty() && Settings::Get().debugLog) {
						std::string line;
						for (auto& [g, shown] : snap->map)
							line += std::format("{}'{}'{} {}", line.empty() ? "" : ", ", g->name.c_str(), shown.overlay ? " (tattoo)" : "", g_drawnBy[g]);
						logger::info("render: draws with scars in the last half minute, by skin: {}", line);
					}
					g_drawnBy.clear();
				}
				if (a_pass && a_pass->geometry && !ShaderHook::CacheKept()) {
					if (auto snap = g_snapshot.load(std::memory_order_acquire); snap && !snap->map.empty())
						if (auto it = snap->map.find(a_pass->geometry); it != snap->map.end() && it->second.skin) {
							const auto&               skin = *it->second.skin;
							ID3D11ShaderResourceView* view = it->second.overlay ? skin.ink.Get() : skin.all.Get();  // a tattoo: the first layer alone
							ctx->PSSetShaderResources(kSlot, 1, &view);
							++g_drawnBy[a_pass->geometry];
							g_bound = true;
							g_markedDraws.fetch_add(1, std::memory_order_relaxed);
							return;
						}
				}
				if (g_bound) {
					ID3D11ShaderResourceView* none = nullptr;
					ctx->PSSetShaderResources(kSlot, 1, &none);
					g_bound = false;
				}
			}
			static inline REL::Relocation<decltype(thunk)> func;
		};
	}

	void Publish(std::shared_ptr<const Snapshot> a_snapshot) { g_snapshot.store(std::move(a_snapshot), std::memory_order_release); }

	bool Paint(const Skin::Mesh& a_mesh, std::shared_ptr<Bake::Geometry>& io_loaded, const Bake::Data& a_data, int a_most, float a_fine, std::shared_ptr<Bake::Target>& io_to, Bake::Area a_where, float* o_share)
	{
		if (!Ready())
			return false;
		if (!io_loaded)
			io_loaded = g_painter.Load(a_mesh);
		if (!io_loaded)
			return false;
		if (const int side = Bake::SideFor(a_mesh, a_fine, a_most); !io_to || io_to->side != side) {
			io_to = g_painter.Make(side);
			a_where = {};
		}
		ComPtr<ID3D11CommandList> list;
		if (!io_to || !g_painter.Paint(g_aside.Get(), *io_loaded, a_data, *io_to, a_where, &a_mesh, o_share))
			return false;
		if (io_to->wantsInk)
			g_painter.Ink(g_aside.Get(), *io_to);  // a tattoo is over it
		if (FAILED(g_aside->FinishCommandList(FALSE, &list)))
			return false;
		std::scoped_lock l(g_lock);
		g_due.push_back(std::move(list));
		g_some.store(true, std::memory_order_release);
		++g_painted;
		return true;
	}

	bool Ink(const std::shared_ptr<Bake::Target>& a_t)
	{
		if (!Ready() || !a_t)
			return false;
		a_t->wantsInk = true;
		ComPtr<ID3D11CommandList> list;
		if (!g_painter.Ink(g_aside.Get(), *a_t) || FAILED(g_aside->FinishCommandList(FALSE, &list)))
			return false;
		std::scoped_lock l(g_lock);
		g_due.push_back(std::move(list));
		g_some.store(true, std::memory_order_release);
		return true;
	}

	void SetRefreshTask(void (*a_task)()) { g_refreshTask = a_task; }

	void InstallHooks()
	{
		g_noise = std::async(std::launch::async, []() { return Noise::Make(); });
		g_fern = std::async(std::launch::async, []() { return Fern::Make(); });
		REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_BSLightingShader[0] };
		SetupGeometryHook::func = vtbl.write_vfunc(0x6, SetupGeometryHook::thunk);
		logger::info("render: BSLightingShader::SetupGeometry hooked");
	}

	void LogStats()
	{
		logger::info("render: draws with marks {} of {}, skins painted {}", g_markedDraws.exchange(0), g_allDraws.exchange(0), g_painted.exchange(0));
	}
}
