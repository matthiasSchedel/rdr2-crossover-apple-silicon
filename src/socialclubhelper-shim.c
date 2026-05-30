/*
 * SocialClubHelper.exe shim - fixes the RDR2/Rockstar launcher blank UI on
 * Wine/CrossOver.
 *
 * Root cause: Rockstar launches CEF processes with --use-gl=swiftshader, which
 * maps to Chromium's removed standalone SwiftShader-GL implementation. Modern
 * Chromium's Windows GL factory has no handler for it, so the renderer can
 * crash before painting the launcher window.
 *
 * Fix: take SocialClubHelper.exe's place, rewrite the raw command line:
 *
 *   --use-gl=swiftshader
 *
 * to:
 *
 *   --use-gl=angle --use-angle=swiftshader
 *
 * then exec the real binary, renamed SocialClubHelper_real.exe. Chromium
 * propagates the corrected GL switches to renderer and GPU children. Handles
 * are inherited so CEF's argv-passed handle values remain valid.
 */
#include <windows.h>
#include <wchar.h>

static void build_real_path(wchar_t *out, DWORD n) {
    GetModuleFileNameW(NULL, out, n);
    wchar_t *p = wcsrchr(out, L'\\');
    if (p) *(p + 1) = 0;
    wcsncat(out, L"SocialClubHelper_real.exe", n - wcslen(out) - 1);
}

/* Skip argv[0], quoted or bare, and leading whitespace. */
static wchar_t *skip_argv0(wchar_t *cl) {
    wchar_t *p = cl;
    if (*p == L'"') {
        p++;
        while (*p && *p != L'"') p++;
        if (*p == L'"') p++;
    } else {
        while (*p && *p != L' ' && *p != L'\t') p++;
    }
    while (*p == L' ' || *p == L'\t') p++;
    return p;
}

static void replace_all(const wchar_t *src, const wchar_t *needle,
                        const wchar_t *repl, wchar_t *dst) {
    size_t nl = wcslen(needle);
    const wchar_t *s = src;
    dst[0] = 0;
    while (*s) {
        const wchar_t *f = wcsstr(s, needle);
        if (!f) {
            wcscat(dst, s);
            break;
        }
        wcsncat(dst, s, (size_t)(f - s));
        wcscat(dst, repl);
        s = f + nl;
    }
}

int WINAPI wWinMain(HINSTANCE h, HINSTANCE hp, PWSTR cmd, int show) {
    (void)h;
    (void)hp;
    (void)cmd;
    (void)show;

    wchar_t real[1024];
    build_real_path(real, 1024);

    wchar_t *full = GetCommandLineW();
    wchar_t *rest = skip_argv0(full);

    static wchar_t swapped[32768];
    replace_all(rest, L"--use-gl=swiftshader",
                L"--use-gl=angle --use-angle=swiftshader", swapped);

    static wchar_t newcl[32768];
    newcl[0] = L'"';
    newcl[1] = 0;
    wcscat(newcl, real);
    wcscat(newcl, L"\" ");
    wcscat(newcl, swapped);

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    ZeroMemory(&pi, sizeof pi);

    if (!CreateProcessW(real, newcl, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi))
        return 1;

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (int)code;
}
