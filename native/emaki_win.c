// The parts of Windows Blood's ui does not reach: a small sound mixer (WASAPI, shared, event driven), known folders and opening links.
#define COBJMACROS
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <shellapi.h>
#include <knownfolders.h>
#include <shlobj.h>
#include <wincodec.h>
#include <commctrl.h>
#include <commdlg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const GUID kEnumClass = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
static const GUID kEnum = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
static const GUID kClient = { 0x1CB9AD4C, 0xDBFA, 0x4C32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } };
static const GUID kRender = { 0xF294ACFC, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } };

#define SLOTS 512
#define VOICES 24
#define RATE 48000

typedef struct { float *pcm; uint32_t n; } Clip;
typedef struct { const Clip *clip; double at, rate; float left, right; } Voice;

static Clip clips[SLOTS];
static Voice voices[VOICES];
static SRWLOCK lock = SRWLOCK_INIT;
static HANDLE wake, worker;
static volatile LONG quitting;

static void mix(float *out, uint32_t frames) {
    memset(out, 0, frames * 2 * sizeof(float));
    AcquireSRWLockExclusive(&lock);
    for (int v = 0; v < VOICES; v++) {
        Voice *o = &voices[v];
        if (!o->clip) continue;
        for (uint32_t i = 0; i < frames; i++) {
            uint32_t k = (uint32_t)o->at;
            if (k + 1 >= o->clip->n) { o->clip = NULL; break; }
            float f = (float)(o->at - k);
            float s = o->clip->pcm[k] * (1.0f - f) + o->clip->pcm[k + 1] * f;
            out[i * 2] += s * o->left;
            out[i * 2 + 1] += s * o->right;
            o->at += o->rate;
        }
    }
    ReleaseSRWLockExclusive(&lock);
    for (uint32_t i = 0; i < frames * 2; i++) out[i] = out[i] / (1.0f + (out[i] < 0 ? -out[i] : out[i]) * 0.3f);
}

static int playing(void) {
    int n = 0;
    AcquireSRWLockShared(&lock);
    for (int v = 0; v < VOICES; v++) n += voices[v].clip != NULL;
    ReleaseSRWLockShared(&lock);
    return n;
}

// One run on the current speaker. Returns when it goes away (headphones pulled out), so the caller can open the next.
static void run(HANDLE ready) {
    IMMDeviceEnumerator *all = NULL; IMMDevice *dev = NULL; IAudioClient *client = NULL; IAudioRenderClient *render = NULL;
    WAVEFORMATEX fmt = { .wFormatTag = WAVE_FORMAT_IEEE_FLOAT, .nChannels = 2, .nSamplesPerSec = RATE, .nAvgBytesPerSec = RATE * 8, .nBlockAlign = 8, .wBitsPerSample = 32 };
    UINT32 size = 0;
    if (FAILED(CoCreateInstance(&kEnumClass, NULL, CLSCTX_ALL, &kEnum, (void **)&all))) goto done;
    if (FAILED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(all, eRender, eConsole, &dev))) goto done;
    if (FAILED(IMMDevice_Activate(dev, &kClient, CLSCTX_ALL, NULL, (void **)&client))) goto done;
    if (FAILED(IAudioClient_Initialize(client, AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 200000, 0, &fmt, NULL))) goto done;
    if (FAILED(IAudioClient_SetEventHandle(client, ready)) || FAILED(IAudioClient_GetBufferSize(client, &size))) goto done;
    if (FAILED(IAudioClient_GetService(client, &kRender, (void **)&render))) goto done;
    int on = 0; DWORD last = GetTickCount();
    while (!quitting) {
        if (!on) {
            // Nothing to play: sleep until the next key instead of feeding silence.
            WaitForSingleObject(wake, INFINITE);
            if (quitting) break;
            if (FAILED(IAudioClient_Start(client))) break;
            on = 1; last = GetTickCount();
        }
        UINT32 full = 0; BYTE *to = NULL;
        if (FAILED(IAudioClient_GetCurrentPadding(client, &full))) break;
        UINT32 room = size - full;
        if (room) {
            if (FAILED(IAudioRenderClient_GetBuffer(render, room, &to))) break;
            mix((float *)to, room);
            if (FAILED(IAudioRenderClient_ReleaseBuffer(render, room, 0))) break;
        }
        if (playing()) last = GetTickCount();
        else if (GetTickCount() - last > 20000) { IAudioClient_Stop(client); on = 0; continue; }
        WaitForSingleObject(ready, 100);
    }
done:
    if (render) IAudioRenderClient_Release(render);
    if (client) { IAudioClient_Stop(client); IAudioClient_Release(client); }
    if (dev) IMMDevice_Release(dev);
    if (all) IMMDeviceEnumerator_Release(all);
}

static DWORD WINAPI speak(LPVOID unused) {
    (void)unused;
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    HANDLE ready = CreateEventW(NULL, FALSE, FALSE, NULL);
    while (!quitting) { run(ready); if (!quitting) WaitForSingleObject(wake, 2000); }
    CloseHandle(ready);
    CoUninitialize();
    return 0;
}

int32_t emaki_sound_open(void) {
    wake = CreateEventW(NULL, FALSE, FALSE, NULL);
    worker = wake ? CreateThread(NULL, 0, speak, NULL, 0, NULL) : NULL;
    return worker != NULL;
}
void emaki_sound_close(void) {
    if (!worker) return;
    InterlockedExchange(&quitting, 1);
    SetEvent(wake);
    WaitForSingleObject(worker, 500);
}
// Clips are loaded once, before anything plays.
void emaki_sound_load(uint32_t slot, const float *pcm, size_t n) {
    if (slot >= SLOTS || clips[slot].pcm) return;
    float *copy = malloc(n * sizeof(float));
    if (!copy) return;
    memcpy(copy, pcm, n * sizeof(float));
    clips[slot] = (Clip){ copy, (uint32_t)n };
}
void emaki_sound_play(uint32_t slot, float gain, float pan, float rate) {
    if (slot >= SLOTS || !clips[slot].pcm || !worker) return;
    AcquireSRWLockExclusive(&lock);
    int best = 0; double oldest = -1.0;
    for (int v = 0; v < VOICES; v++) {
        if (!voices[v].clip) { best = v; break; }
        if (voices[v].at > oldest) { oldest = voices[v].at; best = v; }
    }
    voices[best] = (Voice){ &clips[slot], 0.0, rate, gain * (pan > 0 ? 1.0f - pan : 1.0f), gain * (pan < 0 ? 1.0f + pan : 1.0f) };
    ReleaseSRWLockExclusive(&lock);
    SetEvent(wake);
}

static size_t utf8(const wchar_t *w, uint8_t *out, size_t cap) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, (char *)out, (int)cap, NULL, NULL);
    if (n <= 0) return 0;
    for (int i = 0; i < n; i++) if (out[i] == '\\') out[i] = '/';
    return (size_t)n - 1;
}
// 0: the folder of this program, 1: Documents, 2: settings, 3: where it was started, 4: for passing things.
uint64_t emaki_folder(uint32_t which, uint8_t *out, size_t cap) {
    if (which == 0) {
        wchar_t p[1024];
        DWORD n = GetModuleFileNameW(NULL, p, 1024);
        if (!n || n >= 1024) return 0;
        wchar_t *cut = wcsrchr(p, L'\\');
        if (cut) *cut = 0;
        return utf8(p, out, cap);
    }
    if (which == 3) {
        wchar_t p[1024];
        DWORD n = GetCurrentDirectoryW(1024, p);
        return n && n < 1024 ? utf8(p, out, cap) : 0;
    }
    if (which == 4) {
        wchar_t p[1024];
        DWORD n = GetTempPathW(1024, p);
        if (n > 1 && n < 1024) { p[n - 1] = 0; return utf8(p, out, cap); }
        return 0;
    }
    PWSTR p = NULL; uint64_t got = 0;
    if (SUCCEEDED(SHGetKnownFolderPath(which == 1 ? &FOLDERID_Documents : &FOLDERID_RoamingAppData, 0, NULL, &p))) got = utf8(p, out, cap);
    CoTaskMemFree(p);
    return got;
}
// Opens a web page or a folder. The caller lets nothing else through.
void emaki_open(const uint8_t *s, size_t n) {
    wchar_t w[2048];
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, w, 2047);
    if (k <= 0) return;
    w[k] = 0;
    ShellExecuteW(NULL, L"open", w, NULL, NULL, SW_SHOWNORMAL);
}

// Pictures, through the decoders Windows has: PNG, JPEG, GIF, BMP, TIFF, WebP, HEIC when installed.
static uint8_t *picture; static uint32_t picture_w, picture_h;
static const GUID kWic = { 0xCACAF262, 0x9370, 0x4615, { 0xA1, 0x3B, 0x9F, 0x55, 0x39, 0xDA, 0x4C, 0x0A } };
static const GUID kWicI = { 0xEC5EC8A9, 0xC395, 0x4314, { 0x9C, 0x77, 0x54, 0xD7, 0xA9, 0x35, 0xFF, 0x70 } };
static const GUID kRgba = { 0xF5C7AD2D, 0x6A8D, 0x43DD, { 0xA7, 0xA8, 0xA2, 0x99, 0x35, 0x26, 0x1A, 0xE9 } };
static const GUID kPng = { 0x1B7CFAF4, 0x713F, 0x473C, { 0xBB, 0xCD, 0x61, 0x37, 0x42, 0x5F, 0xAE, 0xAF } };

static IWICImagingFactory *wic(void) {
    static IWICImagingFactory *f;
    if (!f) { CoInitializeEx(NULL, COINIT_APARTMENTTHREADED); CoCreateInstance(&kWic, NULL, CLSCTX_INPROC_SERVER, &kWicI, (void **)&f); }
    return f;
}
static int wide(const uint8_t *s, size_t n, wchar_t *w, int cap) {
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, w, cap - 1);
    if (k <= 0) return 0;
    w[k] = 0;
    for (int i = 0; i < k; i++) if (w[i] == L'/') w[i] = L'\\';
    return k;
}
// Decodes a file, no side longer than `most` and never enlarged more than `grow` times, turned the way the camera was held. The pixels are the caller's to free.
int32_t emaki_decode(IWICImagingFactory *f, const wchar_t *p, uint32_t most, double grow, uint8_t **px, uint32_t *w, uint32_t *h) {
    IWICBitmapDecoder *d = NULL; IWICBitmapFrameDecode *fr = NULL; IWICBitmapScaler *sc = NULL; IWICFormatConverter *co = NULL; IWICBitmapFlipRotator *ro = NULL; IWICMetadataQueryReader *me = NULL;
    int32_t ok = 0;
    uint8_t *to = NULL; *px = NULL; *w = *h = 0;
    if (!f) return 0;
    if (FAILED(IWICImagingFactory_CreateDecoderFromFilename(f, p, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) || FAILED(IWICBitmapDecoder_GetFrame(d, 0, &fr))) goto done;
    UINT iw = 0, ih = 0, turn = WICBitmapTransformRotate0;
    if (FAILED(IWICBitmapFrameDecode_GetSize(fr, &iw, &ih)) || !iw || !ih) goto done;
    if (SUCCEEDED(IWICBitmapFrameDecode_GetMetadataQueryReader(fr, &me))) {
        PROPVARIANT v; PropVariantInit(&v);
        if (SUCCEEDED(IWICMetadataQueryReader_GetMetadataByName(me, L"/app1/ifd/{ushort=274}", &v)) && v.vt == VT_UI2)
            turn = v.uiVal == 3 ? WICBitmapTransformRotate180 : v.uiVal == 6 ? WICBitmapTransformRotate90 : v.uiVal == 8 ? WICBitmapTransformRotate270 : turn;
        PropVariantClear(&v);
    }
    double k = iw > ih ? (double)most / iw : (double)most / ih;
    if (k > grow) k = grow;
    UINT tw = (UINT)(iw * k + 0.5), th = (UINT)(ih * k + 0.5);
    if (!tw) tw = 1;
    if (!th) th = 1;
    if (FAILED(IWICImagingFactory_CreateBitmapScaler(f, &sc)) || FAILED(IWICBitmapScaler_Initialize(sc, (IWICBitmapSource *)fr, tw, th, WICBitmapInterpolationModeFant))) goto done;
    if (FAILED(IWICImagingFactory_CreateFormatConverter(f, &co)) || FAILED(IWICFormatConverter_Initialize(co, (IWICBitmapSource *)sc, &kRgba, WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom))) goto done;
    IWICBitmapSource *last = (IWICBitmapSource *)co; IWICBitmap *kept = NULL;
    if (turn != WICBitmapTransformRotate0 && SUCCEEDED(IWICImagingFactory_CreateBitmapFromSource(f, last, WICBitmapCacheOnLoad, &kept))
        && SUCCEEDED(IWICImagingFactory_CreateBitmapFlipRotator(f, &ro)) && SUCCEEDED(IWICBitmapFlipRotator_Initialize(ro, (IWICBitmapSource *)kept, turn))) {
        last = (IWICBitmapSource *)ro;
        if (turn != WICBitmapTransformRotate180) { UINT t = tw; tw = th; th = t; }
    }
    to = malloc((size_t)tw * th * 4);
    if (to && SUCCEEDED(IWICBitmapSource_CopyPixels(last, NULL, tw * 4, tw * th * 4, to))) { *px = to; *w = tw; *h = th; ok = 1; } else free(to);
    if (kept) IWICBitmap_Release(kept);
done:
    if (me) IWICMetadataQueryReader_Release(me);
    if (ro) IWICBitmapFlipRotator_Release(ro);
    if (co) IWICFormatConverter_Release(co);
    if (sc) IWICBitmapScaler_Release(sc);
    if (fr) IWICBitmapFrameDecode_Release(fr);
    if (d) IWICBitmapDecoder_Release(d);
    return ok;
}
// Opens a picture; emaki_image_pixels hands the pixels over.
int32_t emaki_image_open(const uint8_t *path, size_t n, uint32_t most, uint32_t *w, uint32_t *h) {
    wchar_t p[2048];
    free(picture); picture = NULL; *w = *h = 0;
    if (!wide(path, n, p, 2048) || !emaki_decode(wic(), p, most, 1.0, &picture, w, h)) return 0;
    picture_w = *w; picture_h = *h;
    return 1;
}
int32_t emaki_image_pixels(uint8_t *out, size_t n) {
    if (!picture || n < (size_t)picture_w * picture_h * 4) return 0;
    memcpy(out, picture, (size_t)picture_w * picture_h * 4);
    free(picture); picture = NULL;
    return 1;
}

// Writes file names one to a line.
static uint64_t names(HDROP d, uint8_t *out, size_t cap) {
    UINT n = DragQueryFileW(d, 0xFFFFFFFF, NULL, 0); size_t at = 0;
    for (UINT i = 0; i < n; i++) {
        wchar_t p[2048];
        if (!DragQueryFileW(d, i, p, 2048)) continue;
        size_t k = cap - at > 2 ? utf8(p, out + at, cap - at - 1) : 0;
        if (k) { at += k; out[at++] = '\n'; }
    }
    return at;
}
// A picture on the clipboard is saved as a PNG at `to` (answers 1). Copied files answer with their names and 2 in the top byte.
uint64_t emaki_clip_picture(const uint8_t *to, size_t n, uint8_t *files, size_t cap) {
    wchar_t p[2048]; uint64_t got = 0;
    if (!OpenClipboard(NULL)) return 0;
    HDROP drop = (HDROP)GetClipboardData(CF_HDROP);
    if (drop) { got = names(drop, files, cap); CloseClipboard(); return got ? got | (2ull << 56) : 0; }
    HGLOBAL png = GetClipboardData(RegisterClipboardFormatW(L"PNG"));
    HBITMAP bmp = png ? NULL : (HBITMAP)GetClipboardData(CF_BITMAP);
    if ((png || bmp) && wide(to, n, p, 2048)) {
        if (png) {
            void *data = GlobalLock(png); DWORD wrote = 0;
            HANDLE f = data ? CreateFileW(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL) : INVALID_HANDLE_VALUE;
            if (f != INVALID_HANDLE_VALUE) { got = WriteFile(f, data, (DWORD)GlobalSize(png), &wrote, NULL) && wrote == GlobalSize(png); CloseHandle(f); }
            if (data) GlobalUnlock(png);
        } else {
            IWICImagingFactory *f = wic(); IWICBitmap *b = NULL; IWICStream *st = NULL; IWICBitmapEncoder *en = NULL; IWICBitmapFrameEncode *fr = NULL;
            if (f && SUCCEEDED(IWICImagingFactory_CreateBitmapFromHBITMAP(f, bmp, NULL, WICBitmapIgnoreAlpha, &b)) && SUCCEEDED(IWICImagingFactory_CreateStream(f, &st))
                && SUCCEEDED(IWICStream_InitializeFromFilename(st, p, GENERIC_WRITE)) && SUCCEEDED(IWICImagingFactory_CreateEncoder(f, &kPng, NULL, &en))
                && SUCCEEDED(IWICBitmapEncoder_Initialize(en, (IStream *)st, WICBitmapEncoderNoCache)) && SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(en, &fr, NULL))
                && SUCCEEDED(IWICBitmapFrameEncode_Initialize(fr, NULL)) && SUCCEEDED(IWICBitmapFrameEncode_WriteSource(fr, (IWICBitmapSource *)b, NULL))
                && SUCCEEDED(IWICBitmapFrameEncode_Commit(fr)) && SUCCEEDED(IWICBitmapEncoder_Commit(en))) got = 1;
            if (fr) IWICBitmapFrameEncode_Release(fr);
            if (en) IWICBitmapEncoder_Release(en);
            if (st) IWICStream_Release(st);
            if (b) IWICBitmap_Release(b);
        }
    }
    CloseClipboard();
    return got;
}

static HWND window;
static BOOL CALLBACK find_window(HWND h, LPARAM unused) { (void)unused; if (IsWindowVisible(h) && !GetWindow(h, GW_OWNER)) { window = h; return FALSE; } return TRUE; }

uint64_t emaki_pick_picture(uint8_t *out, size_t cap) {
    wchar_t p[2048] = L"";
    OPENFILENAMEW o = { .lStructSize = sizeof o, .hwndOwner = window, .lpstrFile = p, .nMaxFile = 2048, .Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER,
        .lpstrFilter = L"Pictures\0*.png;*.jpg;*.jpeg;*.gif;*.bmp;*.tif;*.tiff;*.webp;*.heic\0Everything\0*.*\0" };
    return GetOpenFileNameW(&o) ? utf8(p, out, cap) : 0;
}

// Files dropped on the window wait here until the app takes them. All of this is on the window's own thread.
static UINT call_message; static volatile LONG called;
static uint8_t dropped[65536]; static uint64_t dropped_n; static POINT dropped_at;
static LRESULT CALLBACK on_window(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    (void)id; (void)ref;
    if (m == WM_DROPFILES) {
        HDROP d = (HDROP)w;
        DragQueryPoint(d, &dropped_at);
        dropped_n = names(d, dropped, sizeof dropped);
        DragFinish(d);
        SetForegroundWindow(h);
        return 0;
    }
    if (call_message && m == call_message) { called = 1; return 0; }
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, on_window, 1);
    return DefSubclassProc(h, m, w, l);
}
int32_t emaki_drops_begin(void) {
    EnumThreadWindows(GetCurrentThreadId(), find_window, 0);
    if (!window) return 0;
    call_message = RegisterWindowMessageW(L"EmakiCall");
    DragAcceptFiles(window, TRUE);
    return SetWindowSubclass(window, on_window, 1, 0);
}
uint64_t emaki_drops_take(uint8_t *out, size_t cap, float *x, float *y) {
    if (!dropped_n || dropped_n > cap) return 0;
    float k = 96.0f / (float)GetDpiForWindow(window);
    uint64_t n = dropped_n;
    memcpy(out, dropped, n); dropped_n = 0;
    *x = (float)dropped_at.x * k; *y = (float)dropped_at.y * k;
    return n;
}

// For the teaser: hands frames to an encoder.
static HANDLE film_in, film_run;
int32_t emaki_film_open(const uint8_t *cmd, size_t n) {
    wchar_t w[4096]; HANDLE rd = NULL;
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)cmd, (int)n, w, 4095);
    if (k <= 0) return 0;
    w[k] = 0;
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };
    if (!CreatePipe(&rd, &film_in, &sa, 1u << 26)) return 0;
    SetHandleInformation(film_in, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si = { .cb = sizeof si, .dwFlags = STARTF_USESTDHANDLES, .hStdInput = rd, .hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE), .hStdError = GetStdHandle(STD_ERROR_HANDLE) };
    PROCESS_INFORMATION pi = { 0 };
    int32_t ok = CreateProcessW(NULL, w, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(rd);
    if (ok) { CloseHandle(pi.hThread); film_run = pi.hProcess; }
    return ok;
}
void emaki_film_frame(const uint8_t *px, size_t n, uint32_t times) {
    while (times--) for (size_t at = 0; at < n;) { DWORD wrote = 0; if (!WriteFile(film_in, px + at, (DWORD)(n - at), &wrote, NULL) || !wrote) return; at += wrote; }
}
void emaki_film_close(void) { CloseHandle(film_in); WaitForSingleObject(film_run, 60000); CloseHandle(film_run); }

// Agents. The command line finds a running Emaki by its process, leaves a file for it and rings here.
uint32_t emaki_pid(void) { return GetCurrentProcessId(); }
int32_t emaki_called(void) { return InterlockedExchange(&called, 0); }
int32_t emaki_alive(uint32_t pid) {
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); wchar_t name[1024]; DWORD n = 1024, code = 0;
    // From inside a sandbox it may not be looked at, but it is there.
    if (!p) return GetLastError() == ERROR_ACCESS_DENIED;
    int32_t ok = GetExitCodeProcess(p, &code) && code == STILL_ACTIVE && QueryFullProcessImageNameW(p, 0, name, &n) && n > 9 && !_wcsicmp(name + n - 9, L"emaki.exe");
    CloseHandle(p);
    return ok;
}
static BOOL CALLBACK ring(HWND h, LPARAM pid) { DWORD own = 0; GetWindowThreadProcessId(h, &own); if (own == (DWORD)pid) PostMessageW(h, RegisterWindowMessageW(L"EmakiCall"), 0, 0); return TRUE; }
void emaki_ring(uint32_t pid) { EnumWindows(ring, (LPARAM)pid); }

// The full name of a program on the path. The folder one happens to be in does not count.
uint64_t emaki_which(const uint8_t *name, size_t n, uint8_t *out, size_t cap) {
    static wchar_t path[32767]; wchar_t w[256], p[1024];
    DWORD k = GetEnvironmentVariableW(L"PATH", path, 32767);
    if (!k || k >= 32767 || !wide(name, n, w, 256)) return 0;
    if (!SearchPathW(path, w, L".exe", 1024, p, NULL) && !SearchPathW(path, w, L".cmd", 1024, p, NULL)) return 0;
    return p[1] == L':' ? utf8(p, out, cap) : 0;
}
uint64_t emaki_pick_folder(uint8_t *out, size_t cap) {
    IFileOpenDialog *d = NULL; IShellItem *it = NULL; PWSTR p = NULL; uint64_t got = 0;
    if (FAILED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&d))) return 0;
    IFileOpenDialog_SetOptions(d, FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    if (SUCCEEDED(IFileOpenDialog_Show(d, window)) && SUCCEEDED(IFileOpenDialog_GetResult(d, &it)) && SUCCEEDED(IShellItem_GetDisplayName(it, SIGDN_FILESYSPATH, &p))) got = utf8(p, out, cap);
    CoTaskMemFree(p);
    if (it) IShellItem_Release(it);
    IFileOpenDialog_Release(d);
    return got;
}
void emaki_env(const uint8_t *name, size_t n, const uint8_t *value, size_t m) { wchar_t a[128], b[8192]; if (wide(name, n, a, 128)) { int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)value, (int)m, b, 8191); b[k > 0 ? k : 0] = 0; SetEnvironmentVariableW(a, b); } }
// The folder with the emaki command comes first on the path of everything started from here.
void emaki_path_first(const uint8_t *dir, size_t n) {
    static wchar_t old[32767], all[32767]; wchar_t d[1024];
    if (!wide(dir, n, d, 1024)) return;
    DWORD k = GetEnvironmentVariableW(L"PATH", old, 32767);
    if (k >= 32767 - 1100) return;
    wcscpy(all, d); wcscat(all, L";"); if (k) wcscat(all, old);
    SetEnvironmentVariableW(L"PATH", all);
}

// One agent at a time: its words go in by standard input, never on the command line, and it ends with this program.
static HANDLE agent_run, agent_job, agent_out, agent_err;
struct words { HANDLE to; size_t n; uint8_t text[]; };
static DWORD WINAPI feed(LPVOID p) { struct words *w = p; for (size_t at = 0; at < w->n;) { DWORD k = 0; if (!WriteFile(w->to, w->text + at, (DWORD)(w->n - at), &k, NULL) || !k) break; at += k; } CloseHandle(w->to); free(w); return 0; }
int32_t emaki_agent_start(const uint8_t *cmd, size_t cn, const uint8_t *dir, size_t dn, const uint8_t *say, size_t sn) {
    wchar_t c[8192], d[2048]; HANDLE in_r, in_w, out_w, err_w;
    if (agent_run) return 0;
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)cmd, (int)cn, c, 8191);
    if (k <= 0 || !wide(dir, dn, d, 2048)) return 0;
    c[k] = 0;
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };
    if (!CreatePipe(&in_r, &in_w, &sa, 1 << 16)) return 0;
    if (!CreatePipe(&agent_out, &out_w, &sa, 1 << 20)) { CloseHandle(in_r); CloseHandle(in_w); return 0; }
    if (!CreatePipe(&agent_err, &err_w, &sa, 1 << 20)) { CloseHandle(in_r); CloseHandle(in_w); CloseHandle(agent_out); CloseHandle(out_w); return 0; }
    SetHandleInformation(agent_err, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(in_w, HANDLE_FLAG_INHERIT, 0); SetHandleInformation(agent_out, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si = { .cb = sizeof si, .dwFlags = STARTF_USESTDHANDLES, .hStdInput = in_r, .hStdOutput = out_w, .hStdError = err_w };
    PROCESS_INFORMATION pi = { 0 };
    BOOL ok = CreateProcessW(NULL, c, NULL, NULL, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, NULL, d, &si, &pi);
    CloseHandle(in_r); CloseHandle(out_w); CloseHandle(err_w);
    if (!ok) { CloseHandle(in_w); CloseHandle(agent_out); CloseHandle(agent_err); agent_out = agent_err = NULL; return 0; }
    // In a job it can be stopped with everything it started, and ends when this program does. Without that it does not run.
    agent_job = CreateJobObjectW(NULL, NULL);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim = { .BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE };
    struct words *w = malloc(sizeof *w + sn);
    HANDLE t = NULL;
    if (w) { w->to = in_w; w->n = sn; memcpy(w->text, say, sn); }
    if (!w || !agent_job || !SetInformationJobObject(agent_job, JobObjectExtendedLimitInformation, &lim, sizeof lim) || !AssignProcessToJobObject(agent_job, pi.hProcess)
        || !(t = CreateThread(NULL, 0, feed, w, CREATE_SUSPENDED, NULL)) || ResumeThread(pi.hThread) == (DWORD)-1) {
        TerminateProcess(pi.hProcess, 1);
        if (t) { TerminateThread(t, 0); CloseHandle(t); }
        free(w); CloseHandle(in_w); CloseHandle(agent_out); CloseHandle(agent_err); CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        if (agent_job) CloseHandle(agent_job);
        agent_out = agent_err = agent_job = NULL;
        return 0;
    }
    ResumeThread(t); CloseHandle(t); CloseHandle(pi.hThread);
    agent_run = pi.hProcess;
    return 1;
}
// How many bytes of its answer were read; the state is 0 while it works, 1 when it ended well, 2 when it did not, and 4 is
// added when the bytes are what it said on the side: its steps, or what went wrong.
uint64_t emaki_agent_read(uint8_t *out, size_t cap, uint32_t *state) {
    DWORD there = 0, got = 0, code = 0;
    *state = 2;
    if (!agent_run) return 0;
    BOOL ended = WaitForSingleObject(agent_run, 0) == WAIT_OBJECT_0;
    if (PeekNamedPipe(agent_out, NULL, 0, NULL, &there, NULL) && there) ReadFile(agent_out, out, there < cap ? there : (DWORD)cap, &got, NULL);
    if (!got && PeekNamedPipe(agent_err, NULL, 0, NULL, &there, NULL) && there) { ReadFile(agent_err, out, there < cap ? there : (DWORD)cap, &got, NULL); *state = 4; return got; }
    if (!ended || got) { *state = 0; return got; }
    GetExitCodeProcess(agent_run, &code);
    *state = code == 0 ? 1 : 2;
    CloseHandle(agent_run); CloseHandle(agent_out); CloseHandle(agent_err); CloseHandle(agent_job);
    agent_run = agent_out = agent_err = agent_job = NULL;
    return 0;
}
void emaki_agent_stop(void) { if (agent_job) TerminateJobObject(agent_job, 1); }

// The outlines of a line of text as an SVG path, its beginning on the baseline at 0,0. `face` 0 is plain, 1 serif, 2 mono.
uint64_t emaki_text_path(const uint8_t *s, size_t n, uint32_t face, uint32_t bold, uint32_t italic, float size, uint8_t *out, size_t cap, float *width) {
    static const wchar_t *names[] = { L"Segoe UI", L"IBM Plex Serif", L"IBM Plex Mono" };
    wchar_t w[1024]; size_t at = 0;
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, w, 1023);
    *width = 0;
    if (k <= 0) return 0;
    // Drawn large and scaled down, so that whole units are fine enough.
    const float em = 2048.0f, z = size / em;
    HDC d = CreateCompatibleDC(NULL);
    HFONT f = CreateFontW(-2048, 0, 0, 0, bold ? 600 : 400, italic != 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, ANTIALIASED_QUALITY, 0, names[face > 2 ? 0 : face]);
    HGDIOBJ old = SelectObject(d, f); SIZE box = { 0 };
    SetBkMode(d, TRANSPARENT); SetTextAlign(d, TA_BASELINE | TA_LEFT);
    GetTextExtentPoint32W(d, w, k, &box);
    *width = (float)box.cx * z;
    BeginPath(d); TextOutW(d, 0, 0, w, k); EndPath(d);
    int count = GetPath(d, NULL, NULL, 0);
    POINT *p = count > 0 ? malloc((size_t)count * sizeof *p) : NULL; BYTE *t = count > 0 ? malloc((size_t)count) : NULL;
    if (p && t && GetPath(d, p, t, count) == count) {
        for (int i = 0; i < count && at + 160 < cap;) {
            BYTE kind = t[i] & ~PT_CLOSEFIGURE; int many = kind == PT_BEZIERTO ? 3 : 1;
            at += (size_t)snprintf((char *)out + at, cap - at, "%c", kind == PT_MOVETO ? 'M' : kind == PT_LINETO ? 'L' : 'C');
            for (int j = 0; j < many && i + j < count; j++) at += (size_t)snprintf((char *)out + at, cap - at, "%.2f %.2f ", (double)((float)p[i + j].x * z), (double)((float)p[i + j].y * z));
            if (t[i + many - 1] & PT_CLOSEFIGURE) out[at++] = 'Z';
            i += many;
        }
    }
    free(p); free(t);
    SelectObject(d, old); DeleteObject(f); DeleteDC(d);
    return at;
}
void emaki_font_file(const uint8_t *path, size_t n) { wchar_t p[2048]; if (wide(path, n, p, 2048)) AddFontResourceExW(p, FR_PRIVATE, NULL); }
