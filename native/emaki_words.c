// Reads the words in a picture with the text recognition that is part of Windows. Nothing leaves the computer.
// One picture at a time, on a thread of its own: emaki_words_ask starts, emaki_words_take asks whether it is done.
#define COBJMACROS
#include <windows.h>
#include <roapi.h>
#include <winstring.h>
#include <asyncinfo.h>
#include <windows.globalization.h>
#include <windows.storage.streams.h>
#include <windows.graphics.imaging.h>
#include <windows.media.ocr.h>
#include <wincodec.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef __x_ABI_CWindows_CMedia_COcr_CIOcrEngineStatics Engines;
typedef __x_ABI_CWindows_CMedia_COcr_CIOcrEngine Engine;
typedef __x_ABI_CWindows_CMedia_COcr_CIOcrResult Result;
typedef __x_ABI_CWindows_CMedia_COcr_CIOcrLine Line;
typedef __x_ABI_CWindows_CMedia_COcr_CIOcrWord Word;
typedef __FIAsyncOperation_1_Windows__CMedia__COcr__COcrResult Reading;
typedef __FIVectorView_1_Windows__CMedia__COcr__COcrLine Lines;
typedef __FIVectorView_1_Windows__CMedia__COcr__COcrWord Words;
typedef __FIVectorView_1_Windows__CGlobalization__CLanguage Languages;
typedef __x_ABI_CWindows_CGlobalization_CILanguage Language;
typedef __x_ABI_CWindows_CGraphics_CImaging_CISoftwareBitmapStatics Bitmaps;
typedef __x_ABI_CWindows_CGraphics_CImaging_CISoftwareBitmap Bitmap;
typedef __x_ABI_CWindows_CStorage_CStreams_CIBufferFactory Buffers;
typedef __x_ABI_CWindows_CStorage_CStreams_CIBuffer Buffer;

static const GUID kEngines = { 0x5bffa85a, 0x3384, 0x3540, { 0x99, 0x40, 0x69, 0x91, 0x20, 0xd4, 0x28, 0xa8 } };
static const GUID kBitmaps = { 0xdf0385db, 0x672f, 0x4a9d, { 0x80, 0x6e, 0xc2, 0x44, 0x2f, 0x34, 0x3e, 0x86 } };
static const GUID kBuffers = { 0x71af914d, 0xc10f, 0x484b, { 0xbc, 0x50, 0x14, 0xbc, 0x62, 0x3b, 0x3a, 0x27 } };
static const GUID kBytes = { 0x905a0fef, 0xbc53, 0x11df, { 0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda } };
static const GUID kAsync = { 0x00000036, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const GUID kWic = { 0xCACAF262, 0x9370, 0x4615, { 0xA1, 0x3B, 0x9F, 0x55, 0x39, 0xDA, 0x4C, 0x0A } };
static const GUID kWicI = { 0xEC5EC8A9, 0xC395, 0x4314, { 0x9C, 0x77, 0x54, 0xD7, 0xA9, 0x35, 0xFF, 0x70 } };

// robuffer.h has this for C++ only.
typedef struct Bytes Bytes;
typedef struct { HRESULT (STDMETHODCALLTYPE *QueryInterface)(Bytes *, REFIID, void **); ULONG (STDMETHODCALLTYPE *AddRef)(Bytes *); ULONG (STDMETHODCALLTYPE *Release)(Bytes *); HRESULT (STDMETHODCALLTYPE *Buffer)(Bytes *, uint8_t **); } BytesVtbl;
struct Bytes { const BytesVtbl *lpVtbl; };

// In emaki_win.c.
int32_t emaki_decode(IWICImagingFactory *f, const wchar_t *p, uint32_t most, double grow, uint8_t **px, uint32_t *w, uint32_t *h);

enum { IDLE, BUSY, DONE, FAILED };
static volatile LONG state;
static wchar_t path[2048];
static char *found; static size_t found_n, found_cap;

#define DROP(p) do { if (p) (p)->lpVtbl->Release(p); } while (0)

static void *factory(const wchar_t *name, const GUID *iid) {
    HSTRING s = NULL; void *out = NULL;
    if (SUCCEEDED(WindowsCreateString(name, (UINT32)wcslen(name), &s)) && FAILED(RoGetActivationFactory(s, iid, &out))) out = NULL;
    WindowsDeleteString(s);
    return out;
}
static int put(const char *s, size_t n) {
    if (found_n + n > found_cap) {
        size_t cap = (found_cap + n) * 2; char *more = realloc(found, cap);
        if (!more) return 0;
        found = more; found_cap = cap;
    }
    memcpy(found + found_n, s, n); found_n += n;
    return 1;
}
// The person's languages first, or the first one Windows can read.
static Engine *engine_of(Engines *all) {
    Engine *e = NULL;
    if (SUCCEEDED(all->lpVtbl->TryCreateFromUserProfileLanguages(all, &e)) && e) return e;
    Languages *some = NULL; Language *one = NULL; e = NULL;
    if (SUCCEEDED(all->lpVtbl->get_AvailableRecognizerLanguages(all, &some)) && some && SUCCEEDED(some->lpVtbl->GetAt(some, 0, &one)) && one) all->lpVtbl->TryCreateFromLanguage(all, one, &e);
    DROP(one); DROP(some);
    return e;
}
static Bitmap *bitmap_of(const uint8_t *px, uint32_t w, uint32_t h) {
    Buffers *bf = factory(L"Windows.Storage.Streams.Buffer", &kBuffers); Bitmaps *bs = factory(L"Windows.Graphics.Imaging.SoftwareBitmap", &kBitmaps);
    Buffer *b = NULL; Bytes *raw = NULL; Bitmap *out = NULL; uint8_t *to = NULL; UINT32 n = w * h * 4;
    if (bf && bs && SUCCEEDED(bf->lpVtbl->Create(bf, n, &b)) && SUCCEEDED(b->lpVtbl->put_Length(b, n))
        && SUCCEEDED(b->lpVtbl->QueryInterface(b, &kBytes, (void **)&raw)) && SUCCEEDED(raw->lpVtbl->Buffer(raw, &to))) {
        // See-through parts are white, as paper is.
        for (size_t i = 0; i < n; i += 4) {
            uint32_t a = px[i + 3];
            to[i] = (uint8_t)((px[i + 2] * a + 255 * (255 - a)) / 255); to[i + 1] = (uint8_t)((px[i + 1] * a + 255 * (255 - a)) / 255); to[i + 2] = (uint8_t)((px[i] * a + 255 * (255 - a)) / 255); to[i + 3] = 255;
        }
        if (FAILED(bs->lpVtbl->CreateCopyFromBuffer(bs, b, BitmapPixelFormat_Bgra8, (INT32)w, (INT32)h, &out))) out = NULL;
    }
    DROP(raw); DROP(b); DROP(bf); DROP(bs);
    return out;
}
// One word to a line: x, y, width and height in ten thousandths of the picture, then the word. An empty line ends a row.
static int write_down(Result *r, double w, double h) {
    Lines *ls = NULL; UINT32 n = 0; int ok = 1;
    if (FAILED(r->lpVtbl->get_Lines(r, &ls)) || !ls) return 0;
    ls->lpVtbl->get_Size(ls, &n);
    for (UINT32 i = 0; i < n && ok; i++) {
        Line *l = NULL; Words *ws = NULL; UINT32 m = 0;
        if (SUCCEEDED(ls->lpVtbl->GetAt(ls, i, &l)) && SUCCEEDED(l->lpVtbl->get_Words(l, &ws))) ws->lpVtbl->get_Size(ws, &m);
        for (UINT32 k = 0; k < m && ok; k++) {
            Word *o = NULL; HSTRING s = NULL; struct __x_ABI_CWindows_CFoundation_CRect q = { 0 };
            if (SUCCEEDED(ws->lpVtbl->GetAt(ws, k, &o)) && SUCCEEDED(o->lpVtbl->get_BoundingRect(o, &q)) && SUCCEEDED(o->lpVtbl->get_Text(o, &s))) {
                UINT32 len = 0; const wchar_t *t = WindowsGetStringRawBuffer(s, &len); char line[1100];
                int at = snprintf(line, 80, "%d %d %d %d ", (int)(q.X / w * 1e4 + 0.5), (int)(q.Y / h * 1e4 + 0.5), (int)(q.Width / w * 1e4 + 0.5), (int)(q.Height / h * 1e4 + 0.5));
                int got = len ? WideCharToMultiByte(CP_UTF8, 0, t, (int)len, line + at, 1000, NULL, NULL) : 0;
                if (got > 0) { line[at + got] = '\n'; ok = put(line, (size_t)(at + got + 1)); }
            }
            WindowsDeleteString(s); DROP(o);
        }
        if (ok && m) ok = put("\n", 1);
        DROP(ws); DROP(l);
    }
    DROP(ls);
    return ok;
}
static int read_words(void) {
    Engines *all = factory(L"Windows.Media.Ocr.OcrEngine", &kEngines); Engine *e = all ? engine_of(all) : NULL;
    IWICImagingFactory *f = NULL; uint8_t *px = NULL; uint32_t w = 0, h = 0; UINT32 most = 0; int ok = 0;
    Bitmap *b = NULL; Reading *op = NULL; IAsyncInfo *info = NULL; Result *r = NULL;
    if (e && SUCCEEDED(all->lpVtbl->get_MaxImageDimension(all, &most)) && SUCCEEDED(CoCreateInstance(&kWic, NULL, CLSCTX_INPROC_SERVER, &kWicI, (void **)&f))
        // Small letters are read better when they are made larger first.
        && emaki_decode(f, path, most < 3200 ? most : 3200, 2.0, &px, &w, &h) && (b = bitmap_of(px, w, h))
        && SUCCEEDED(e->lpVtbl->RecognizeAsync(e, b, &op)) && SUCCEEDED(op->lpVtbl->QueryInterface(op, &kAsync, (void **)&info))) {
        AsyncStatus s = Started;
        // A minute is more than any picture needs.
        for (int i = 0; i < 6000 && SUCCEEDED(IAsyncInfo_get_Status(info, &s)) && s == Started; i++) Sleep(10);
        if (s == Completed && SUCCEEDED(op->lpVtbl->GetResults(op, &r)) && r) ok = write_down(r, w, h);
        else if (s == Started) IAsyncInfo_Cancel(info);
    }
    DROP(r); DROP(info); DROP(op); DROP(b); DROP(f); DROP(e); DROP(all);
    free(px);
    return ok;
}
static DWORD WINAPI work(void *unused) {
    (void)unused;
    HRESULT began = RoInitialize(RO_INIT_MULTITHREADED);
    int ok = read_words();
    if (SUCCEEDED(began)) RoUninitialize();
    InterlockedExchange(&state, ok ? DONE : FAILED);
    return 0;
}

// Answers 0 when another picture is still being read, or this one cannot be.
int32_t emaki_words_ask(const uint8_t *p, size_t n) {
    if (state != IDLE) return 0;
    int k = MultiByteToWideChar(CP_UTF8, 0, (const char *)p, (int)n, path, 2047);
    if (k <= 0) return 0;
    path[k] = 0;
    for (int i = 0; i < k; i++) if (path[i] == L'/') path[i] = L'\\';
    found_n = 0;
    InterlockedExchange(&state, BUSY);
    HANDLE t = CreateThread(NULL, 0, work, NULL, 0, NULL);
    if (!t) { InterlockedExchange(&state, IDLE); return 0; }
    SetThreadPriority(t, THREAD_PRIORITY_BELOW_NORMAL);
    CloseHandle(t);
    return 1;
}
// `how`: 0 nothing to read, 1 still reading, 2 done, 3 it did not work. After 2 and 3 the next can be asked for.
uint64_t emaki_words_take(uint8_t *out, size_t cap, uint32_t *how) {
    LONG s = InterlockedCompareExchange(&state, IDLE, IDLE);
    *how = (uint32_t)s;
    if (s != DONE && s != FAILED) return 0;
    size_t n = s == DONE ? found_n : 0;
    // More than fits ends with a whole line.
    if (n > cap) { n = cap; while (n && found[n - 1] != '\n') n--; }
    if (n) memcpy(out, found, n);
    free(found); found = NULL; found_n = found_cap = 0;
    InterlockedExchange(&state, IDLE);
    return n;
}