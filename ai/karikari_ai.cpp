// karikari から使う入口。同時に呼ぶのは 1 つのスレッドだけ（karikari の側で守る）
#include <windows.h>
#include <memory>
#include <string>
#include "waifu2x.h"

static std::unique_ptr<Waifu2x> g_net;
static std::string g_param;

static const void* Data(const wchar_t* name, size_t& size)
{
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&Data, &self);
    HRSRC r = FindResourceW(self, name, (LPCWSTR)RT_RCDATA);
    HGLOBAL g = r ? LoadResource(self, r) : nullptr;
    size = r ? SizeofResource(self, r) : 0;
    return g ? LockResource(g) : nullptr;
}

extern "C" __declspec(dllexport) void KaiStop()
{
    if (!g_net) return;
    g_net.reset();
    ncnn::destroy_gpu_instance();
}

// 使えるようにする。0 = 使える、それ以外 = この PC では使えない（Vulkan の GPU が無いなど）
extern "C" __declspec(dllexport) int KaiStart()
{
    if (g_net) return 0;
    if (ncnn::create_gpu_instance() != 0 || ncnn::get_gpu_count() == 0) { ncnn::destroy_gpu_instance(); return -1; }
    const int gpu = ncnn::get_default_gpu_index();
    if (ncnn::get_gpu_info(gpu).type() == 3) { ncnn::destroy_gpu_instance(); return -1; } // CPU で動く見せかけの GPU。遅すぎる
    size_t ps = 0, ms = 0;
    const void* param = Data(L"PARAM", ps);
    const void* model = Data(L"MODEL", ms);
    if (!param || !model) { ncnn::destroy_gpu_instance(); return -2; }
    g_param.assign((const char*)param, ps);
    g_net = std::make_unique<Waifu2x>(gpu);
    g_net->noise = 2;
    g_net->scale = 2;
    g_net->prepadding = 18;
    const uint32_t mb = ncnn::get_gpu_device(gpu)->get_heap_budget();
    g_net->tilesize = mb > 1330 ? 200 : 100; // 大きいほど GPU のメモリを使う
    if (g_net->load(g_param.c_str(), (const unsigned char*)model) != 0) { KaiStop(); return -2; }
    return 0;
}

// BGR（1 画素 3 バイト、すき間なし）を縦横 2 倍にする。out は w*2 * h*2 * 3 バイト。
// 0 = できた、-2 = やめた、ほかは失敗
extern "C" __declspec(dllexport) int KaiUpscale(const unsigned char* bgr, int w, int h, unsigned char* out,
                                                 int (*cancelled)(void*), void* ctx)
{
    if (!g_net || w <= 0 || h <= 0) return -1;
    const ncnn::Mat in(w, h, (void*)bgr, (size_t)3, 3);
    ncnn::Mat res(w * 2, h * 2, (void*)out, (size_t)3, 3);
    g_net->cancelled = cancelled;
    g_net->cancel_ctx = ctx;
    return g_net->process(in, res);
}
