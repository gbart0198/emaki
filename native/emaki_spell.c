// Looks words up in the dictionaries that are part of Windows. Nothing leaves the computer.
#define COBJMACROS
#include <windows.h>
#include <spellcheck.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>

static const GUID kFactory = { 0x7AB36653, 0x1796, 0x484B, { 0xBD, 0xFA, 0xE7, 0x4F, 0x1D, 0xB7, 0xC1, 0xDC } };
static const GUID kFactoryI = { 0x8E018A9D, 0x2415, 0x4677, { 0xBF, 0x08, 0x79, 0x4E, 0xA6, 0x1F, 0x94, 0xBB } };

static ISpellCheckerFactory *all;
static ISpellChecker *one;
static wchar_t one_is[LOCALE_NAME_MAX_LENGTH];

static ISpellCheckerFactory *factory(void) {
    static int tried;
    if (!all && !tried) {
        tried = 1;
        CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        if (FAILED(CoCreateInstance(&kFactory, NULL, CLSCTX_INPROC_SERVER, &kFactoryI, (void **)&all))) all = NULL;
    }
    return all;
}
static int wide(const uint8_t *s, size_t n, wchar_t *out, int cap) {
    int k = n ? MultiByteToWideChar(CP_UTF8, 0, (const char *)s, (int)n, out, cap - 1) : 0;
    out[k] = 0;
    return k;
}
static uint64_t give(const wchar_t *w, uint8_t *out, size_t cap) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, (int)wcslen(w), (char *)out, (int)cap, NULL, NULL);
    return n > 0 ? (uint64_t)n : 0;
}
static ISpellChecker *checker(const wchar_t *language) {
    if (one && !wcscmp(one_is, language)) return one;
    if (one) { ISpellChecker_Release(one); one = NULL; }
    if (!factory() || FAILED(ISpellCheckerFactory_CreateSpellChecker(all, language, &one))) { one = NULL; return NULL; }
    wcsncpy(one_is, language, LOCALE_NAME_MAX_LENGTH - 1);
    return one;
}

// The person's own language, whatever the text is in, or English where Windows has no dictionary for it.
uint64_t emaki_spell_language(const uint8_t *near_text, size_t n, uint8_t *out, size_t cap) {
    (void)near_text; (void)n;
    wchar_t own[LOCALE_NAME_MAX_LENGTH]; BOOL there = FALSE;
    if (!factory()) return 0;
    if (GetUserDefaultLocaleName(own, LOCALE_NAME_MAX_LENGTH) && SUCCEEDED(ISpellCheckerFactory_IsSupported(all, own, &there)) && there) return give(own, out, cap);
    if (SUCCEEDED(ISpellCheckerFactory_IsSupported(all, L"en-US", &there)) && there) return give(L"en-US", out, cap);
    return 0;
}
// `how`: 0 it is right, 1 unknown. Hands over what Windows would write instead, its own correction or else its first
// suggestion, and under it a line for each of its other suggestions.
uint64_t emaki_spell(const uint8_t *word, size_t n, const uint8_t *language, size_t ln, uint8_t *out, size_t cap, uint32_t *how) {
    wchar_t w[256], l[LOCALE_NAME_MAX_LENGTH]; uint64_t got = 0;
    IEnumSpellingError *errors = NULL; ISpellingError *e = NULL;
    *how = 0;
    if (!wide(word, n, w, 256) || !wide(language, ln, l, LOCALE_NAME_MAX_LENGTH)) return 0;
    ISpellChecker *c = checker(l);
    if (!c || FAILED(ISpellChecker_Check(c, w, &errors)) || !errors) return 0;
    if (IEnumSpellingError_Next(errors, &e) == S_OK && e) {
        CORRECTIVE_ACTION what = CORRECTIVE_ACTION_NONE; LPWSTR better = NULL;
        *how = 1;
        ISpellingError_get_CorrectiveAction(e, &what);
        if (what == CORRECTIVE_ACTION_REPLACE) ISpellingError_get_Replacement(e, &better);
        else if (what == CORRECTIVE_ACTION_GET_SUGGESTIONS) {
            IEnumString *some = NULL;
            if (SUCCEEDED(ISpellChecker_Suggest(c, w, &some)) && some) { if (IEnumString_Next(some, 1, &better, NULL) != S_OK) better = NULL;
                if (better) got = give(better, out, cap);
                LPWSTR more = NULL;
                for (int i = 0; got && i < 7 && IEnumString_Next(some, 1, &more, NULL) == S_OK; i++) {
                    uint64_t k = got + 1 < cap ? give(more, out + got + 1, cap - got - 1) : 0;
                    if (k) { out[got] = '\n'; got += k + 1; }
                    CoTaskMemFree(more);
                }
                IEnumString_Release(some);
            }
        }
        if (better) { if (!got) got = give(better, out, cap); CoTaskMemFree(better); }
        ISpellingError_Release(e);
    }
    IEnumSpellingError_Release(errors);
    return got;
}
