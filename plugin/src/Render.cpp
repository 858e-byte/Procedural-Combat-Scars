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

#include <deque>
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
		// 0.9.45: a few a frame, in order: a body with a hundred marks was painted within one frame, and the game stood still for it
		struct Due
		{
			ComPtr<ID3D11CommandList>     list;
			float                         cost = 0;  // a body of 2048 x 2048 texels, for each mark on it: 1
			std::shared_ptr<Bake::Target> done;      // painted whole once this one is run
		};
		std::deque<Due>                        g_due;
		constexpr float                        kFrameMs = 2.5f, kPart = 10.0f;  // the card's time a frame, about; the cost of one part
		std::atomic<float>                     g_msPerCost{ 0.15f };            // as this card does it: measured
		float Cost(float a_share, int a_side, int a_marks) { return a_share * static_cast<float>(a_side) * static_cast<float>(a_side) / (2048.0f * 2048.0f) * static_cast<float>(a_marks + 6); }

		std::atomic<bool>  g_wantStep{ false };
		void (*g_stepTask)() = nullptr;
		std::atomic<float> g_spent{ 0.0f };  // the main thread's, ms, since the last frame

		// render thread: how long the card took for what was run in a frame, read some frames later
		class Watch
		{
		public:
			bool Begin(ID3D11DeviceContext* a_ctx)
			{
				auto& r = _r[_at];
				if (r.on)
					return false;
				if (!r.span) {
					ComPtr<ID3D11Device>     dev;
					const D3D11_QUERY_DESC   t{ D3D11_QUERY_TIMESTAMP, 0 }, d{ D3D11_QUERY_TIMESTAMP_DISJOINT, 0 };
					a_ctx->GetDevice(&dev);
					if (FAILED(dev->CreateQuery(&d, &r.span)) || FAILED(dev->CreateQuery(&t, &r.a)) || FAILED(dev->CreateQuery(&t, &r.b))) {
						r = {};
						return false;
					}
				}
				a_ctx->Begin(r.span.Get());
				a_ctx->End(r.a.Get());
				return true;
			}
			void End(ID3D11DeviceContext* a_ctx, float a_cost)
			{
				auto& r = _r[_at];
				a_ctx->End(r.b.Get());
				a_ctx->End(r.span.Get());
				r.on = true;
				r.cost = a_cost;
				_at = (_at + 1) % _r.size();
			}
			// ms, and the cost it was for; false: none told yet
			bool Read(ID3D11DeviceContext* a_ctx, double& o_ms, float& o_cost)
			{
				for (auto& r : _r) {
					D3D11_QUERY_DATA_TIMESTAMP_DISJOINT j{};
					UINT64                              a = 0, b = 0;
					if (!r.on || a_ctx->GetData(r.span.Get(), &j, sizeof(j), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK || a_ctx->GetData(r.a.Get(), &a, 8, D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK ||
						a_ctx->GetData(r.b.Get(), &b, 8, D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK)
						continue;
					r.on = false;
					if (j.Disjoint || !j.Frequency || b < a)
						continue;
					o_ms = 1000.0 * static_cast<double>(b - a) / static_cast<double>(j.Frequency);
					o_cost = r.cost;
					return true;
				}
				return false;
			}

		private:
			struct One
			{
				ComPtr<ID3D11Query> span, a, b;
				float               cost = 0;
				bool                on = false;
			};
			std::array<One, 8> _r;
			std::size_t        _at = 0;
		};
		Watch g_watch;

		// render thread, once a frame: the hitches, and our share in them, for the log
		struct Frames
		{
			std::chrono::steady_clock::time_point last{}, told{}, line{};
			std::uint32_t                         id = 0;
			double                                usual = 16.0;  // ms a frame
			int                                   n = 0, hitches = 0, ours = 0;
			double                                sum = 0, worst = 0, cpu = 0, cpuMost = 0, gpu = 0, gpuMost = 0;
			float                                 run = 0;  // the cost run in the frame that ends now
		} g_frames;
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

		void OnFrame(ID3D11DeviceContext* a_ctx, std::chrono::steady_clock::time_point a_now)
		{
			auto&        f = g_frames;
			const double ms = std::chrono::duration<double, std::milli>(a_now - f.last).count();
			const double cpu = g_spent.exchange(0.0f);
			const double guess = f.run * g_msPerCost.load();
			const bool   counts = f.last.time_since_epoch().count() && ms < 1500.0;  // else a load, a menu
			f.last = a_now;
			f.run = 0;
			double took = 0;
			float  cost = 0;
			while (g_watch.Read(a_ctx, took, cost)) {
				f.gpu += took;
				f.gpuMost = (std::max)(f.gpuMost, took);
				if (cost > 1.0f)
					g_msPerCost = std::clamp(0.8f * g_msPerCost.load() + 0.2f * static_cast<float>(took) / cost, 0.01f, 3.0f);
			}
			f.cpu += cpu;
			f.cpuMost = (std::max)(f.cpuMost, cpu);
			if (counts) {
				++f.n;
				f.sum += ms;
				if (ms > f.usual * 1.8 && ms > f.usual + 12.0) {
					++f.hitches;
					f.worst = (std::max)(f.worst, ms);
					const bool ours = cpu + guess > 0.3 * (ms - f.usual);
					f.ours += ours;
					if (Settings::Get().debugLog && ours && a_now - f.line > 2s) {
						f.line = a_now;
						logger::info("frames: one of {:.0f} ms (usually {:.0f}): ours {:.1f} ms of the processor, about {:.1f} of the graphics card", ms, f.usual, cpu, guess);
					}
				}
				f.usual += (std::min)(ms - f.usual, f.usual) * 0.03;
			}
			if (a_now - f.told > 60s) {
				if (f.n > 100 && Settings::Get().debugLog)
					logger::info("frames: {} in the last minute, {:.1f} ms each; {} hitch(es), the worst {:.0f} ms, {} with a part of ours; ours in all: processor {:.0f} ms (most {:.1f}), graphics card {:.0f} ms (most {:.1f})", f.n, f.sum / f.n,
						f.hitches, f.worst, f.ours, f.cpu, f.cpuMost, f.gpu, f.gpuMost);
				f.told = a_now;
				f.n = f.hitches = f.ours = 0;
				f.sum = f.worst = f.cpu = f.cpuMost = f.gpu = f.gpuMost = 0;
			}
		}

		// render thread, once a frame: what is to be painted, as much as a frame can bear
		void RunDue(ID3D11DeviceContext* a_ctx)
		{
			std::vector<Due> now;
			float            cost = 0;
			{
				std::scoped_lock l(g_lock);
				const float      most = kFrameMs / g_msPerCost.load();
				while (!g_due.empty() && (now.empty() || cost + g_due.front().cost <= most)) {
					cost += g_due.front().cost;
					now.push_back(std::move(g_due.front()));
					g_due.pop_front();
				}
				g_some.store(!g_due.empty(), std::memory_order_release);
			}
			const bool timed = g_watch.Begin(a_ctx);
			for (auto& d : now)
				a_ctx->ExecuteCommandList(d.list.Get(), TRUE);
			if (timed)
				g_watch.End(a_ctx, cost);
			g_frames.run += cost;
			std::scoped_lock l(g_lock);
			for (auto& d : now)
				if (d.done) {
					d.done->ready = true;
					d.done->before.reset();
				}
		}

		std::vector<char> File(const char* a_name)
		{
			std::ifstream in(std::string("Data\\Shaders\\PCS\\") + a_name, std::ios::binary);
			return std::vector<char>(std::istreambuf_iterator<char>(in), {});
		}

		// 0.9.61: one at a time: a game that loads makes the painter (Prepare), and a painting may ask for it then
		std::mutex g_readyLock;

		// main thread: all that painting needs. The noise is worked out aside, a second or two after the start. a_wait: that noise is waited
		// for, four seconds at most (a save loaded as the game starts). The log tells when it was made and how long it took: the first time
		// the card meets new painting shaders it held the game for two seconds (0.9.45: 2130 ms, 0.9.55: 2105 ms; 49 to 120 ms otherwise)
		bool Ready(const char* a_when = "at the first painting", bool a_wait = false)
		{
			std::scoped_lock one(g_readyLock);
			if (g_painter.Ok())
				return true;
			if (g_d3dFailed || !g_noise.valid() || !g_fern.valid())
				return false;
			if (a_wait) {
				const auto until = std::chrono::steady_clock::now() + 4s;
				static_cast<void>(g_noise.wait_until(until));
				static_cast<void>(g_fern.wait_until(until));
			}
			if (g_noise.wait_for(0s) != std::future_status::ready || g_fern.wait_for(0s) != std::future_status::ready)
				return false;
			auto device = reinterpret_cast<ID3D11Device*>(RE::BSGraphics::Renderer::GetDevice());
			if (!device)
				return false;
			const auto  start = std::chrono::steady_clock::now();
			const auto  since = [](std::chrono::steady_clock::time_point a_from) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a_from).count(); };
			const auto  t = g_noise.get();
			const auto  vs = File("Bake_vs.cso"), ps = File("Bake_ps.cso"), sl = File("Bake_slope.cso"), as = File("Bake_aside.cso");
			const char* why = "ok";
			double      shaders = 0.0;
			if (vs.empty() || ps.empty() || sl.empty() || as.empty())
				why = "FAILED: Data\\Shaders\\PCS\\Bake_*.cso not found";
			else if (!MakeTexture(device, t.noise, 2, DXGI_FORMAT_R16G16_UNORM, &g_noiseViews[0]) || !MakeTexture(device, t.points, 4, DXGI_FORMAT_R16G16B16A16_UNORM, &g_noiseViews[1]) || !MakeFern(device, g_fern.get(), &g_noiseViews[2]))
				why = "FAILED: no noise";
			else if (FAILED(device->CreateDeferredContext(0, &g_aside)))
				why = "FAILED: no deferred context";
			else {
				const auto from = std::chrono::steady_clock::now();
				if (!g_painter.Start(device, vs.data(), vs.size(), ps.data(), ps.size(), sl.data(), sl.size(), as.data(), as.size(), { g_noiseViews[0], g_noiseViews[1], g_noiseViews[2] }))
					why = "FAILED: the painting shader";
				shaders = since(from);
			}
			g_d3dFailed = !g_painter.Ok();
			logger::info("render: painter {}, made {} in {:.0f} ms (its shaders: {:.0f} ms)", why, a_when, since(start), shaders);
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
				auto*      state = RE::BSGraphics::State::GetSingleton();
				const auto id = state ? state->GetFrameCount() : 0u;
				if ((id != g_frames.id && now - g_frames.last > 2ms) || now - g_frames.last > 100ms) {  // a new frame
					g_frames.id = id;
					OnFrame(ctx, now);
					Settings::KeepChanges(now);
					if (g_some.load(std::memory_order_acquire))
						RunDue(ctx);
					if (g_stepTask && g_wantStep.exchange(false))
						if (auto tasks = SKSE::GetTaskInterface())
							tasks->AddTask(g_stepTask);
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
							const auto*               shown = it->second.skin.get();
							if (!shown->ready && shown->before)
								shown = shown->before.get();
							const auto&               skin = *shown;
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

	void Prepare() { Ready("as a game loads", true); }

	bool Paint(const Skin::Mesh& a_mesh, std::shared_ptr<Bake::Geometry>& io_loaded, const Bake::Data& a_data, int a_most, float a_fine, std::shared_ptr<Bake::Target>& io_to, Bake::Area a_where, float* o_share)
	{
		if (!Ready())
			return false;
		if (!io_loaded)
			io_loaded = g_painter.Load(a_mesh);
		if (!io_loaded)
			return false;
		const int side = Bake::SideFor(io_loaded->perUnit, a_fine, a_most);
		if (!io_to || io_to->side != side)
			a_where = {};
		Bake::Job job;
		if (!g_painter.Begin(*io_loaded, a_data, a_where, &a_mesh, job))
			return false;
		if (o_share)
			*o_share = job.share;
		// 0.9.45: in parts, over several frames, when it is a lot; then on new textures if all of it is painted again, the old ones shown meanwhile
		const float cost = Cost(job.share, side, job.nMarks);
		const UINT  parts = static_cast<UINT>(std::clamp(std::ceil(cost / kPart), 1.0f, 32.0f));
		if (!io_to || io_to->side != side || (job.all && parts > 1)) {
			auto made = g_painter.Make(side);
			if (!made)
				return false;
			made->ready = false;
			if (io_to) {
				made->wantsInk = io_to->wantsInk;
				std::scoped_lock l(g_lock);
				made->before = io_to->ready ? std::shared_ptr<const Bake::Target>(io_to) : io_to->before;
			}
			io_to = std::move(made);
		}
		if (!job.count)
			return true;
		std::vector<Due> due;
		const auto       keep = [&](float a_cost) {
			Due d;
			d.cost = a_cost;
			if (FAILED(g_aside->FinishCommandList(FALSE, &d.list)))
				return false;
			due.push_back(std::move(d));
			return true;
		};
		const UINT each = (job.count / 3 + parts - 1) / parts * 3;
		bool       ok = true;
		for (UINT at = 0; ok && at < job.count; at += each) {
			ok = g_painter.Main(g_aside.Get(), job, *io_to, at, (std::min)(each, job.count - at));
			if (at + each >= job.count) {
				ok = ok && g_painter.Sides(g_aside.Get(), job, *io_to) && g_painter.End(g_aside.Get(), job, *io_to);
				if (io_to->wantsInk)
					g_painter.Ink(g_aside.Get(), *io_to);  // a tattoo is over it
			}
			ok = keep(cost / static_cast<float>(parts)) && ok;
		}
		if (!ok)
			return false;
		due.back().done = io_to;
		std::scoped_lock l(g_lock);
		std::ranges::move(due, std::back_inserter(g_due));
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
		g_due.push_back({ std::move(list), 0.0f, nullptr });
		g_some.store(true, std::memory_order_release);
		return true;
	}

	void SetStepTask(void (*a_task)()) { g_stepTask = a_task; }
	void WantStep() { g_wantStep = true; }
	void Spent(double a_ms) { g_spent.fetch_add(static_cast<float>(a_ms)); }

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
