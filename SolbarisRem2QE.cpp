#include <windows.h>
#include <cstdint>

static DWORD WINAPI AudioThread(LPVOID) {
    const unsigned sr = 11025;
    const unsigned n = sr * 15;
    uint8_t* buf = new uint8_t[n];

    for (unsigned t = 0; t < n; t++) {
        uint32_t x = t;
        buf[t] = (uint8_t)((x & (x>>8) & x & (x>>4) & (x*3)) + ((x & (x>>4)) * (x>>8)));
    }

    WAVEFORMATEX fmt = {WAVE_FORMAT_PCM, 1, sr, sr, 1, 8, 0};
    HWAVEOUT hw;
    waveOutOpen(&hw, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL);

    WAVEHDR hdr = {(LPSTR)buf, n, 0, 0, 0, 0, 0, 0};
    waveOutPrepareHeader(hw, &hdr, sizeof(hdr));
    waveOutWrite(hw, &hdr, sizeof(hdr));

    Sleep(15000);

    waveOutUnprepareHeader(hw, &hdr, sizeof(hdr));
    waveOutClose(hw);
    delete[] buf;
    return 0;
}

extern "C" void __stdcall payload3(void*) {
    int width  = GetSystemMetrics(0);
    int height = GetSystemMetrics(1);
    int pixels = width * height;

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize        = 0x28;
    bmi.bmiHeader.biWidth       = width;
    bmi.bmiHeader.biHeight      = -height;
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 0x20;
    bmi.bmiHeader.biCompression = 0;

    uint32_t* buf = new uint32_t[pixels];
    int counter = 0;

    static bool started = false;
    if (!started) {
        started = true;
        HANDLE h = CreateThread(nullptr, 0, AudioThread, nullptr, 0, nullptr);
        if (h) CloseHandle(h);
    }

    DWORD startTime = GetTickCount();

    while (true) {
        if (GetTickCount() - startTime >= 15000) break;

        HDC hdcScreen = GetDC(nullptr);
        HDC hdcMem    = CreateCompatibleDC(hdcScreen);
        HBITMAP hbm   = CreateCompatibleBitmap(hdcScreen, width, height);
        HGDIOBJ old   = SelectObject(hdcMem, hbm);

        BitBlt(hdcMem, 0, 0, width, height, hdcScreen, 0, 0, 0x00cc0020);
        GetDIBits(hdcScreen, hbm, 0, height, buf, &bmi, 0);

        for (int i = 0; i < pixels; i++) {
            uint8_t* p = (uint8_t*)buf + i * 4;
            p[2] ^= (uint8_t)(i + counter);
            p[1]  = (uint8_t)(p[1] + (i - counter));
            p[0] ^= (uint8_t)(counter * 2);
        }

        SetDIBitsToDevice(hdcScreen, 0, 0, width, height, 0, 0, 0, height, buf, &bmi, 0);

        SelectObject(hdcMem, old);
        DeleteObject(hbm);
        DeleteDC(hdcMem);
        ReleaseDC(nullptr, hdcScreen);

        counter += 2;
        Sleep(10);
    }

    delete[] buf;
}

int main() {
    payload3(nullptr);
    return 0;
}
