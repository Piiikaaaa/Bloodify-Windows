// The sky of the StarryNight theme (spicetify-themes; shooting stars after Delroy Prithvi, both MIT), under the window.
// Everything is painted once, into pictures of its own, and Windows' compositor moves and fades them: the program draws
// nothing while the stars fall. Included by `d3d.c`, whose composition device and layers it uses.
#pragma once
#include <math.h>

#define SKY_STARS 420
#define SKY_GLOWS 36
#define SKY_FALLING 4
#define SKY_HEAD 16          // of a falling star's picture: its head's middle, from the left and the bottom
#define SKY_TRAIL 232        // and the picture's side

typedef struct Fade Fade;
typedef struct Anim Anim;
struct Fade { const struct { void *unknown[3]; HRESULT(STDMETHODCALLTYPE *SetOpacityAnim)(Fade *, Anim *); HRESULT(STDMETHODCALLTYPE *SetOpacity)(Fade *, float); } *lpVtbl; };
struct Anim { const struct { void *unknown[3], *no[2]; HRESULT(STDMETHODCALLTYPE *AddCubic)(Anim *, double, float, float, float, float); void *no2[1]; HRESULT(STDMETHODCALLTYPE *AddRepeat)(Anim *, double, double); } *lpVtbl; };

static struct {
    bool on;
    ID3D11Device *device;
    ID3D11DeviceContext *c;
    Layer *back, *stars, *glow[SKY_GLOWS], *fall[SKY_FALLING];
    UINT wide, high;
} g_sky;

static uint32_t sky_seed;
static float sky_random(float from, float to) {
    sky_seed = sky_seed * 1664525u + 1013904223u;
    return from + (to - from) * (float)(sky_seed >> 8) / 16777216.0f;
}
// A pixel of the colour `rgb`, `a` of it there, as the compositor wants it.
static uint32_t sky_ink(uint32_t rgb, float a) {
    a = a < 0 ? 0 : a > 1 ? 1 : a;
    return (uint32_t)(a * 255) << 24 | (uint32_t)((rgb >> 16 & 255) * a) << 16 | (uint32_t)((rgb >> 8 & 255) * a) << 8 | (uint32_t)((rgb & 255) * a);
}
static void sky_dot(uint32_t *p, UINT w, UINT h, float x, float y, float r, uint32_t rgb, float alpha) {
    for (int j = (int)(y - r - 1); j <= (int)(y + r + 1); j++)
        for (int i = (int)(x - r - 1); i <= (int)(x + r + 1); i++) {
            if (i < 0 || j < 0 || i >= (int)w || j >= (int)h) continue;
            float d = hypotf((float)i + 0.5f - x, (float)j + 0.5f - y);
            float a = alpha * (r + 0.5f - d > 1 ? 1 : r + 0.5f - d);
            if (a > 0 && sky_ink(rgb, a) >> 24 > p[(size_t)j * w + i] >> 24) p[(size_t)j * w + i] = sky_ink(rgb, a);
        }
}
// A soft light around a point, `reach` pixels far.
static void sky_shine(uint32_t *p, UINT w, UINT h, float x, float y, float reach, uint32_t rgb, float alpha) {
    for (int j = (int)(y - reach); j <= (int)(y + reach); j++)
        for (int i = (int)(x - reach); i <= (int)(x + reach); i++) {
            if (i < 0 || j < 0 || i >= (int)w || j >= (int)h) continue;
            float k = 1 - hypotf((float)i + 0.5f - x, (float)j + 0.5f - y) / reach;
            if (k > 0 && sky_ink(rgb, alpha * k * k) >> 24 > p[(size_t)j * w + i] >> 24) p[(size_t)j * w + i] = sky_ink(rgb, alpha * k * k);
        }
}
// A picture of those pixels, shown once and never drawn again.
static IDXGISwapChain1 *sky_picture(const uint32_t *pixels, UINT w, UINT h) {
    IDXGIDevice *d = NULL;
    IDXGIAdapter *a = NULL;
    IDXGIFactory2 *f = NULL;
    IDXGISwapChain1 *chain = NULL;
    ID3D11Texture2D *out = NULL;
    HRESULT e = ID3D11Device_QueryInterface(g_sky.device, &IID_IDXGIDevice, (void **)&d);
    if (SUCCEEDED(e)) e = IDXGIDevice_GetAdapter(d, &a);
    if (SUCCEEDED(e)) e = IDXGIAdapter_GetParent(a, &IID_IDXGIFactory2, (void **)&f);
    DXGI_SWAP_CHAIN_DESC1 c = {.Width = w, .Height = h, .Format = DXGI_FORMAT_B8G8R8A8_UNORM, .SampleDesc = {1, 0}, .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT, .BufferCount = 2, .Scaling = DXGI_SCALING_STRETCH, .SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL, .AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED};
    if (SUCCEEDED(e)) e = IDXGIFactory2_CreateSwapChainForComposition(f, (IUnknown *)g_sky.device, &c, NULL, &chain);
    if (SUCCEEDED(e)) e = IDXGISwapChain1_GetBuffer(chain, 0, &IID_ID3D11Texture2D, (void **)&out);
    if (SUCCEEDED(e)) {
        ID3D11DeviceContext_UpdateSubresource(g_sky.c, (ID3D11Resource *)out, 0, NULL, pixels, w * 4, 0);
        e = IDXGISwapChain1_Present(chain, 0, 0);
    }
    LET_GO(out); LET_GO(f); LET_GO(a); LET_GO(d);
    if (FAILED(e)) LET_GO(chain);
    return chain;
}
// A layer above the others that are there, with `content` on it.
static Layer *sky_layer(IDXGISwapChain1 *content) {
    Layer *l = NULL;
    if (!content || FAILED(g_under.maker->lpVtbl->CreateVisual(g_under.maker, &l))) return NULL;
    if (FAILED(l->lpVtbl->SetContent(l, (IUnknown *)content)) || FAILED(g_under.sky->lpVtbl->AddVisual(g_under.sky, l, FALSE, NULL))) LET_GO(l);
    return l;
}

static Anim *sky_anim(void) {
    Anim *a = NULL;
    return SUCCEEDED(g_under.maker->lpVtbl->CreateAnimation(g_under.maker, &a)) ? a : NULL;
}
// A straight way from `from` to `to` in `seconds`, rest there, and again every `period`.
static Anim *sky_way(float from, float to, float seconds, float period) {
    Anim *a = sky_anim();
    if (!a) return NULL;
    a->lpVtbl->AddCubic(a, 0, from, (to - from) / seconds, 0, 0);
    a->lpVtbl->AddCubic(a, seconds, to, 0, 0, 0);
    a->lpVtbl->AddRepeat(a, period, period);
    return a;
}
// Sends the falling stars off, each from a place of its own, for a window `w` by `h`.
static void sky_launch(float w, float h) {
    static const float takes[SKY_FALLING] = {3, 4, 5, 6}, rests[SKY_FALLING] = {2.5f, 4.5f, 3.5f, 5};
    for (int i = 0; i < SKY_FALLING; i++) {
        Layer *l = g_sky.fall[i];
        if (!l) continue;
        // Most come in over the top, the rest from the right.
        bool top = i < 3;
        float x = top ? w * (0.2f + 0.27f * (float)i) + sky_random(0, w * 0.2f) : w;
        float y = top ? -(float)SKY_TRAIL : sky_random(0, h * 0.5f) - SKY_TRAIL;
        float way = 1060; // 1500 along the slant
        Anim *ax = sky_way(x, x - way, takes[i], takes[i] + rests[i]), *ay = sky_way(y, y + way, takes[i], takes[i] + rests[i]);
        if (ax) { l->lpVtbl->SetOffsetXAnim(l, ax); IUnknown_Release((IUnknown *)ax); }
        if (ay) { l->lpVtbl->SetOffsetYAnim(l, ay); IUnknown_Release((IUnknown *)ay); }
        // It burns out over the last third of its way, and is not seen while it rests.
        Fade *f = NULL;
        Anim *a = sky_anim();
        if (a && SUCCEEDED(g_under.maker->lpVtbl->CreateEffectGroup(g_under.maker, &f))) {
            a->lpVtbl->AddCubic(a, 0, 1, 0, 0, 0);
            a->lpVtbl->AddCubic(a, takes[i] * 0.7, 1, -1 / (takes[i] * 0.3f), 0, 0);
            a->lpVtbl->AddCubic(a, takes[i], 0, 0, 0, 0);
            a->lpVtbl->AddRepeat(a, takes[i] + rests[i], takes[i] + rests[i]);
            f->lpVtbl->SetOpacityAnim(f, a);
            l->lpVtbl->SetEffect(l, (IUnknown *)f);
        }
        LET_GO(f);
        if (a) IUnknown_Release((IUnknown *)a);
    }
}
// Fits the gradient to the window. `g_layer_lock` is held.
static void sky_fit(void) {
    RECT r;
    if (!g_sky.on || !GetClientRect(g_window, &r) || !r.right || !r.bottom) return;
    const float m[6] = {(float)r.right / 4, 0, 0, (float)r.bottom / 256, 0, 0};
    g_sky.back->lpVtbl->SetTransform(g_sky.back, m);
    if ((UINT)r.right != g_sky.wide || (UINT)r.bottom != g_sky.high) {
        g_sky.wide = (UINT)r.right;
        g_sky.high = (UINT)r.bottom;
        sky_launch((float)r.right, (float)r.bottom);
    }
}
static void sky_drop(void) {
    if (g_under.sky) g_under.sky->lpVtbl->RemoveAllVisuals(g_under.sky);
    LET_GO(g_sky.back); LET_GO(g_sky.stars);
    for (int i = 0; i < SKY_GLOWS; i++) LET_GO(g_sky.glow[i]);
    for (int i = 0; i < SKY_FALLING; i++) LET_GO(g_sky.fall[i]);
    LET_GO(g_sky.c); LET_GO(g_sky.device);
    g_sky.on = false;
    g_sky.wide = g_sky.high = 0;
}
// Makes the layers. `g_layer_lock` is held and the composition is there.
static bool sky_make(uint32_t top, uint32_t foot, uint32_t star, uint32_t falling) {
    if (FAILED(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT, NULL, 0, D3D11_SDK_VERSION, &g_sky.device, NULL, &g_sky.c)) &&
        FAILED(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_WARP, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT, NULL, 0, D3D11_SDK_VERSION, &g_sky.device, NULL, &g_sky.c))) return false;
    // As large as the largest the window gets: then it never has to be painted again.
    UINT w = (UINT)GetSystemMetrics(SM_CXVIRTUALSCREEN), h = (UINT)GetSystemMetrics(SM_CYVIRTUALSCREEN);
    w = w < 1280 ? 1280 : w > 3840 ? 3840 : w;
    h = h < 720 ? 720 : h > 2160 ? 2160 : h;
    uint32_t *p = calloc((size_t)w * h, 4);
    if (!p) return false;
    sky_seed = 20261231u;
    uint32_t strip[256 * 4];
    for (int y = 0; y < 256; y++) {
        uint32_t c = 0xff000000u;
        for (int s = 0; s <= 16; s += 8) c |= ((top >> s & 255) * (255 - y) + (foot >> s & 255) * y) / 255 << s;
        for (int x = 0; x < 4; x++) strip[y * 4 + x] = c;
    }
    IDXGISwapChain1 *back = sky_picture(strip, 4, 256);
    g_sky.back = sky_layer(back);
    LET_GO(back);
    // As many stars to the screen as the theme has to a window.
    int many = (int)((float)SKY_STARS * ((float)w * (float)h) / (1920.0f * 1080.0f));
    for (int i = 0; i < many; i++) sky_dot(p, w, h, sky_random(0, (float)w), sky_random(0, (float)h), sky_random(0, 1) < 0.5f ? 0.6f : 1.1f, star, sky_random(0.5f, 1));
    IDXGISwapChain1 *stars = sky_picture(p, w, h);
    g_sky.stars = sky_layer(stars);
    LET_GO(stars);
    free(p);
    // Some stars twinkle: one small picture, in many places, fading in four rhythms of five seconds.
    static uint32_t glow[20 * 20];
    memset(glow, 0, sizeof glow);
    sky_shine(glow, 20, 20, 10, 10, 9, star, 0.55f);
    sky_dot(glow, 20, 20, 10, 10, 1.2f, star, 1);
    IDXGISwapChain1 *light = sky_picture(glow, 20, 20);
    for (int i = 0; i < SKY_GLOWS; i++) {
        Layer *l = g_sky.glow[i] = sky_layer(light);
        if (!l) continue;
        l->lpVtbl->SetOffsetX(l, floorf(sky_random(0, (float)w)));
        l->lpVtbl->SetOffsetY(l, floorf(sky_random(0, (float)h)));
        Fade *f = NULL;
        Anim *a = sky_anim();
        if (a && SUCCEEDED(g_under.maker->lpVtbl->CreateEffectGroup(g_under.maker, &f))) {
            // Out in a second, dark for two, back in one, lit for one; each rhythm begins a while later.
            float late = (float)(i % 4) * 1.25f;
            a->lpVtbl->AddCubic(a, 0, 1, 0, 0, 0);
            a->lpVtbl->AddCubic(a, late + 0.01, 1, -1, 0, 0);
            a->lpVtbl->AddCubic(a, late + 1.01, 0, 0, 0, 0);
            a->lpVtbl->AddCubic(a, late + 3.01, 0, 1, 0, 0);
            a->lpVtbl->AddCubic(a, late + 4.01, 1, 0, 0, 0);
            a->lpVtbl->AddRepeat(a, late + 5.01, 5);
            f->lpVtbl->SetOpacityAnim(f, a);
            l->lpVtbl->SetEffect(l, (IUnknown *)f);
        }
        LET_GO(f);
        if (a) IUnknown_Release((IUnknown *)a);
    }
    LET_GO(light);
    // A falling star: its head with a halo, and behind it, up and to the right, a tail that fades out.
    uint32_t *t = calloc(SKY_TRAIL * SKY_TRAIL, 4);
    if (!t) return false;
    float hx = SKY_HEAD, hy = SKY_TRAIL - SKY_HEAD;
    for (int i = 0; i <= 848; i++) { // 212 either way: 300 along the slant
        float k = (float)i / 848;
        sky_dot(t, SKY_TRAIL, SKY_TRAIL, hx + 212 * k, hy - 212 * k, 0.6f, falling, 0.9f * (1 - k));
    }
    sky_shine(t, SKY_TRAIL, SKY_TRAIL, hx, hy, 14, falling, 0.45f);
    sky_dot(t, SKY_TRAIL, SKY_TRAIL, hx, hy, 2.2f, falling, 1);
    IDXGISwapChain1 *trail = sky_picture(t, SKY_TRAIL, SKY_TRAIL);
    for (int i = 0; i < SKY_FALLING; i++) {
        g_sky.fall[i] = sky_layer(trail);
        if (g_sky.fall[i]) g_sky.fall[i]->lpVtbl->SetOffsetY(g_sky.fall[i], -(float)SKY_TRAIL);
    }
    LET_GO(trail);
    free(t);
    g_sky.on = g_sky.back != NULL;
    return g_sky.on;
}
