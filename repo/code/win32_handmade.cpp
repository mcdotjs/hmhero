#include "handmade.h"

#include <dsound.h>
#include <libloaderapi.h>
#include <math.h>
#include <minwindef.h>
#include <mmeapi.h>
#include <stdint.h>
#include <windef.h>
#include <windows.h>
#include <winerror.h>
#include <xinput.h>

#define internal static
#define local_persist static // locally scoped, but persisting
#define global_variable static

#define Pi32 3.14159265359f
// typedef unsigned char uint8; or use cstdint || stdint.h
typedef uint8_t  uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;
typedef int8_t   int8;
typedef int16_t  int16;
typedef int32_t  int32;
typedef int64_t  int64;

typedef int32 bool32;

typedef float  real32;
typedef double real64;

// NOTE: pixels are always 32-bits wide, little endian 0x xx RR GG BB
// memory ordered BB GG RR xx
struct win32_offscreen_buffer {
    BITMAPINFO Info;
    void *     Memory;
    int        Width;
    int        Height;
    int        Pitch;
};

global_variable bool32                 GlobalRunning;
global_variable win32_offscreen_buffer GlobalBackBuffer;
global_variable LPDIRECTSOUNDBUFFER    GlobalSecondaryBuffer;

struct win32_window_dimension {
    int Width;
    int Height;
};

// NOTE: hmmmm ... from xinput.h is just this two needed
// so we load them dinamically
// than you can access them trough pointer
//
// produce *** this line, so dont need it
// typedef DWORD WINAPI x_input_get_state(
//     DWORD         dwUserIndex, // Index of the gamer associated with the
//     device XINPUT_STATE *pState       // Receives the current state
// );
//
// again ***
// typedef DWORD WINAPI x_input_set_state(
//     DWORD dwUserIndex, // Index of the gamer associated with the device
//     XINPUT_VIBRATION
//         *pVibration // The vibration information to send to the controller
// );
// DAY6 29 min or QA
//
#define X_INPUT_GET_STATE(name)                                                \
    DWORD WINAPI name(DWORD dwUserIndex, XINPUT_STATE *pState)

// this line ***
typedef X_INPUT_GET_STATE(x_input_get_state);

X_INPUT_GET_STATE(XInputGetStateStub)
{
    return ERROR_DEVICE_NOT_CONNECTED;
}

global_variable x_input_get_state *XInputGetState_ = XInputGetStateStub;
#define XInputGetState XInputGetState_

#define X_INPUT_SET_STATE(name)                                                \
    DWORD WINAPI name(DWORD dwUserIndex, XINPUT_VIBRATION *pVibration)

typedef X_INPUT_SET_STATE(x_input_set_state);

X_INPUT_SET_STATE(XInputSetStateStub)
{
    return ERROR_DEVICE_NOT_CONNECTED;
}

global_variable x_input_set_state *XInputSetState_ = XInputSetStateStub;
#define XInputSetState XInputSetState_

#define DIRECT_SOUND_CREATE(name)                                              \
    HRESULT WINAPI name(                                                       \
        LPCGUID pcGuidDevice, LPDIRECTSOUND *ppDS, LPUNKNOWN pUnkOuter)

typedef DIRECT_SOUND_CREATE(direct_sound_create);

internal void Win32LoadXInput(void)
{
    HMODULE XInputLibrary = LoadLibraryA("xinput1_4.dll");
    if (!XInputLibrary) {
        XInputLibrary = LoadLibraryA("xinput9_1_0.dll");
    }
    if (XInputLibrary) {
        XInputGetState = (x_input_get_state *) GetProcAddress(XInputLibrary,
            "XInputGetState");
        XInputSetState = (x_input_set_state *) GetProcAddress(XInputLibrary,
            "XInputSetState");
    }
    else {
        // TODO: diagnostics
    }
}

/*
 *
 * POINTER ALIASING
 *
 * when two pointers could point to same memory,
 * and the compiler doesn't know if a write to one of those
 * pointers might effect read from the other
 *
 *
 * */
internal void Win32InitDSound(HWND  Window,
                              int32 SamplesPerSecond,
                              int32 BufferSize)
{
    // NOTE: 1. load library
    HMODULE DSoundLibrary = LoadLibraryA("dsound.dll");
    if (DSoundLibrary) {
        // NOTE: 2. get a DirectSound object
        direct_sound_create *DirectSoundCreate =
            (direct_sound_create *) GetProcAddress(DSoundLibrary,
                                                   "DirectSoundCreate");
        LPDIRECTSOUND DirectSound;
        // NOTE: succeeded is just like ...return ERROR_DEVICE_NOT_CONNECTED; in
        // xinput stuff... some windows magic ...
        if (DirectSoundCreate
            && SUCCEEDED(DirectSoundCreate(0, &DirectSound, 0))) {
            WAVEFORMATEX WaveFormat   = {};
            WaveFormat.wFormatTag     = WAVE_FORMAT_PCM;
            WaveFormat.nChannels      = 2;
            WaveFormat.nSamplesPerSec = SamplesPerSecond;
            WaveFormat.wBitsPerSample = 16; // CD is in 16 bits
            WaveFormat.nBlockAlign    =
                (WaveFormat.nChannels * WaveFormat.wBitsPerSample) / 8;
            WaveFormat.nAvgBytesPerSec =
                WaveFormat.nSamplesPerSec * WaveFormat.nBlockAlign;
            WaveFormat.cbSize = 0;
            if (SUCCEEDED(
                DirectSound->SetCooperativeLevel(Window, DSSCL_PRIORITY))) {
                DSBUFFERDESC BufferDescription = {};
                BufferDescription.dwFlags      = DSBCAPS_PRIMARYBUFFER;
                BufferDescription.dwSize       = sizeof(BufferDescription);

                // NOTE: 3. create primary buffer
                // this is not use as buffer
                // this is just telling windows this is the sound we wanna play
                // legacy basically
                LPDIRECTSOUNDBUFFER PrimaryBuffer;
                if (SUCCEEDED(DirectSound->CreateSoundBuffer(
                    &BufferDescription, &PrimaryBuffer, 0))) {
                    HRESULT Error = PrimaryBuffer->SetFormat(&WaveFormat);
                    if (SUCCEEDED(Error)) {
                        OutputDebugStringA("PrimaryBuffer format was set.\n");
                    }
                    else {
                        // TODO: diagnostics
                    }
                }
                else {
                    // TODO: diagnostics
                }
            }
            else {
                // TODO: diagnostics
            }
            // NOTE: 3. create secondary buffer
            DSBUFFERDESC BufferDescription  = {};
            BufferDescription.dwSize        = sizeof(BufferDescription);
            BufferDescription.dwFlags       = 0;
            BufferDescription.dwBufferBytes = BufferSize;
            BufferDescription.lpwfxFormat   = &WaveFormat;
            HRESULT Error                   = DirectSound->CreateSoundBuffer(
                &BufferDescription,
                &GlobalSecondaryBuffer,
                0);
            if (SUCCEEDED(Error)) {
                OutputDebugStringA("SecondaryBuffer was created.\n");
                // NOTE: 4. start it playing DELLLLLEETED
            }
            else {
                // TODO: diagnostics
            }
        }
        else {
            // TODO: diagnostics
        }
    }
};

internal win32_window_dimension Win32GetWindowDimension(HWND Window)
{
    win32_window_dimension Result;
    RECT                   WindowRect;

    GetClientRect(Window, &WindowRect);
    Result.Width  = WindowRect.right - WindowRect.left;
    Result.Height = WindowRect.bottom - WindowRect.top;

    return Result;
};

internal void RenderWeirdGradient(win32_offscreen_buffer *Buffer,
                                  int                     XOffset,
                                  int                     YOffset)
{
    int Width = Buffer->Width;
    // NOTE: we need it for shifting byte by byte
    // because C it multiply by size of thing being pointed to
    // (if uint16...it will be moved by two )
    uint8 *Row = (uint8 *) Buffer->Memory; // get the row
    for (int Y = 0; Y < Buffer->Height; ++Y) {
        uint32 *Pixel = (uint32 *) Row; // get the pixel of the row
        for (int X = 0; X < Buffer->Width; ++X) {
            // xx RR GG BB xx RR GG BB
            uint8 Blue  = (uint8) (X + XOffset);
            uint8 Green = (uint8) (Y + YOffset);
            *Pixel++    = ((Blue << 8) | Green);
            // NOTE: *Pixel = *Pixel + 1*sizeof(uint32) // a that is 4

            // Playing
            // uint8 Blue  = X;
            // uint8 Green = Y;
            // uint8 Red   = 255;
            // *Pixel++    = ((X + Y) << 16) * XOffset;
        }
        // row is in bytes, Pitch is in bytes ... not in uint8
        Row += Buffer->Pitch;
        // OR
        // Row = (uint8 *) Pixel;
    }
}

internal void Win32ResizeDIBSection(win32_offscreen_buffer *Buffer,
                                    int                     Width,
                                    int                     Height)
{
    if (Buffer->Memory) {
        // NOTE: when debugging use VirtualProtect with NO_ACCESS
        // then if buggy code want to touch that memory, you will see it
        VirtualFree(Buffer->Memory, 0, MEM_RELEASE);
    }

    Buffer->Height = Height;
    Buffer->Width  = Width;

    Buffer->Info.bmiHeader.biSize  = sizeof(Buffer->Info.bmiHeader);
    Buffer->Info.bmiHeader.biWidth = Buffer->Width;

    // NOTE: when biHeight is negative, this is clue to Windows to treat
    // this bitmap
    //  as top-down ... meannig that first three bytes are RGB of top left
    //  pixel
    Buffer->Info.bmiHeader.biHeight = -Buffer->Height;
    Buffer->Info.bmiHeader.biPlanes = 1;
    Buffer->Info.bmiHeader.biBitCount = 32;
    Buffer->Info.bmiHeader.biCompression = BI_RGB;
    int BitesPerPixel = 4;
    int BitmapMemorySize = (Buffer->Width * Buffer->Height) * BitesPerPixel;
    Buffer->Memory = VirtualAlloc(
        0,
        BitmapMemorySize,
        MEM_RESERVE | MEM_COMMIT,
        PAGE_READWRITE);

    Buffer->Pitch = Buffer->Width * BitesPerPixel;
}

internal void Win32DisplayBufferInWindow(HDC                     DeviceContext,
                                         int                     WindowWidth,
                                         int                     WindowHeight,
                                         win32_offscreen_buffer *Buffer)
{
    /*
     * NOTE:
     * we have 2D bitmap, but 1D representation of it
     * because memory is just series of bytes
     * so we need to store somthing 2D in 3D
     *
     * */
    StretchDIBits(DeviceContext,
                  // X,
                  // Y,
                  // Width,
                  // Height,
                  // X,
                  // Y,
                  // Width,
                  // Height,
                  0,
                  0,
                  WindowWidth,
                  WindowHeight,
                  0,
                  0,
                  Buffer->Width,
                  Buffer->Height,
                  Buffer->Memory,
                  &Buffer->Info,
                  DIB_RGB_COLORS,
                  SRCCOPY);
}

struct win32_sound_output {
    int    SamplesPerSecond;
    int    ToneHz;
    uint32 RunningSampleIndex;
    int    WavePeriod;
    int    BytesPerSample;
    int    SecondaryBufferSize;
    int16  ToneVolume;
    real32 tSine;
    int    LatencySampleCount;
};

win32_sound_output SoundOutput = {};

internal LRESULT CALLBACK Win32MainWindowCallback(HWND   Window,
                                                  UINT   Message,
                                                  WPARAM WParam,
                                                  LPARAM LParam
    )
{
    LRESULT Result = 0;

    switch (Message) {
    // case WM_SIZE: {
    // } break;

    case WM_DESTROY: {
        // TODO: handle this with message to user
        OutputDebugStringA("WM_DESTROY");
    }
    break;

    case WM_CLOSE: {
        GlobalRunning = false;
        // TODO: handle this with error - recreate window?
        OutputDebugStringA("WM_CLOSE");
    }
    break;

    case WM_ACTIVATEAPP: {
        OutputDebugStringA("WM_ACTIVATEAPP");
    }
    break;
    // NOTE: later
    // case WM_SETCURSOR: {
    //     SetCursor(0);
    // } break;

    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
    case WM_KEYDOWN:
    case WM_KEYUP: {
        uint32 VKCode = WParam;
        // NOTE:
        // https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-syskeydown
        //  I am not gona get 0 or 1, Im gettin 0 or bit 30
        bool32 WasDown = ((LParam & (1 << 30)) != 0);
        bool32 IsDown  = ((LParam & (1 << 31)) == 0);
        if (WasDown != IsDown) {
            if (VKCode == VK_UP) {
                OutputDebugStringA("up\n");
            }
            else if (VKCode == VK_DOWN) {
                OutputDebugStringA("down\n");
            }
            else if (VKCode == VK_RIGHT) {
                OutputDebugStringA("right\n");
            }
            else if (VKCode == VK_LEFT) {
                OutputDebugStringA("left\n");
            }
            else if (VKCode == VK_ESCAPE) {
                OutputDebugStringA("esc: ");
                if (IsDown) {
                    OutputDebugStringA("is down");
                }

                if (WasDown) {
                    OutputDebugStringA("was down");
                }
                GlobalRunning = false;
                OutputDebugStringA("esc\n");
            }
            else if (VKCode == VK_SPACE) {
                //NOTE: this is not good to do
                SoundOutput.ToneHz     = 512;
                SoundOutput.WavePeriod =
                    SoundOutput.SamplesPerSecond / SoundOutput.ToneHz;
                OutputDebugStringA("space\n");
            }
            else if (VKCode == 'A') {
                OutputDebugStringA("a\n");
            }
            else if (VKCode == 'W') {
                OutputDebugStringA("w\n");
            }
            else if (VKCode == 'S') {
                SoundOutput.ToneHz     = 256;
                SoundOutput.WavePeriod =
                    SoundOutput.SamplesPerSecond / SoundOutput.ToneHz;
                OutputDebugStringA("s\n");
            }
            else if (VKCode == 'D') {
                OutputDebugStringA("d\n");
            }
            else if (VKCode == 'F') {
                OutputDebugStringA("f\n");
            }
        }
        bool32 AltKeyWasDown = (LParam & (1 << 29));
        if ((VKCode == VK_F4) && AltKeyWasDown) {
            GlobalRunning = false;
        }
    }
    break;

    case WM_PAINT: {
        PAINTSTRUCT PaintStruct;

        HDC DeviceContext = BeginPaint(Window, &PaintStruct);

        win32_window_dimension Dimension = Win32GetWindowDimension(Window);
        Win32DisplayBufferInWindow(DeviceContext,
                                   Dimension.Width,
                                   Dimension.Height,
                                   &GlobalBackBuffer);
        // NOTE: povies windowsu ze vsetko co mal namalovat namaloval... all
        // was done
        EndPaint(Window, &PaintStruct);
    }
    default: {
        Result = DefWindowProc(Window, Message, WParam, LParam);
    }
    break;
    }
    return Result;
}


internal void Win32FillSoundBuffer(win32_sound_output *SoundOutput,
                                   DWORD               BytesToLock,
                                   DWORD               BytesToWrite)
{
    VOID *Region1;
    DWORD Region1Size;
    VOID *Region2;
    DWORD Region2Size;

    if (SUCCEEDED(GlobalSecondaryBuffer->Lock(BytesToLock,
        BytesToWrite,
        &Region1,
        &Region1Size,
        &Region2,
        &Region2Size,
        0))) {
        DWORD  Region1SampleCount = Region1Size / SoundOutput->BytesPerSample;
        int16 *SampleOut          = (int16 *) Region1;
        for (DWORD SampleIndex = 0; SampleIndex < Region1SampleCount;
             ++SampleIndex) {
            SoundOutput->tSine += 2.0f * Pi32 * 1.0f / (real32) SoundOutput->
                WavePeriod;
            real32 SineValue = sinf(SoundOutput->tSine);
            //BUG: sound skip
            // real32 t = 2.0f * Pi32 * (real32) SoundOutput->RunningSampleIndex
            //            / (real32) SoundOutput->WavePeriod;
            // real32 SineValue = sinf(t);

            int16 SampleValue = (int16) (SineValue * SoundOutput->ToneVolume);
            *SampleOut++      = SampleValue;
            *SampleOut++      = SampleValue;
            ++SoundOutput->RunningSampleIndex;
        }

        DWORD Region2SampleCount = Region2Size / SoundOutput->BytesPerSample;
        SampleOut                = (int16 *) Region2;
        for (DWORD SampleIndex = 0; SampleIndex < Region2SampleCount;
             ++SampleIndex) {
            SoundOutput->tSine += 2.0f * Pi32 * 1.0f / (real32) SoundOutput->
                WavePeriod;
            real32 SineValue = sinf(SoundOutput->tSine);
            // real32 t = 2.0f * Pi32 * (real32) SoundOutput->RunningSampleIndex
            //            / (real32) SoundOutput->WavePeriod;
            // real32 SineValue = sinf(t);
            int16 SampleValue = (int16) (SineValue * SoundOutput->ToneVolume);

            *SampleOut++ = SampleValue;
            *SampleOut++ = SampleValue;
            ++SoundOutput->RunningSampleIndex;
        }
        GlobalSecondaryBuffer->Unlock(
            Region1,
            Region1Size,
            Region2,
            Region2Size);
    }
}

int CALLBACK WinMain(HINSTANCE Instance,
                     HINSTANCE PrevInstance,
                     PSTR      CommandLine,
                     int       ShowCode)
{
    LARGE_INTEGER PerformanceFrequency;
    QueryPerformanceFrequency(&PerformanceFrequency);
    int64 PerfCounterFrequency = PerformanceFrequency.QuadPart;

    // NOTE: stack overflow
    // uint8 BigOldHeavyBlockOfMemory[ 2 * 1024 * 1024] = {};
    Win32LoadXInput();
    WNDCLASSA WindowClass = {};
    Win32ResizeDIBSection(&GlobalBackBuffer, 1280, 720);
    WindowClass.style = CS_HREDRAW | CS_VREDRAW
                        | CS_OWNDC; // when resizing window refresh whole
    // window, not just changed parts
    WindowClass.lpfnWndProc   = Win32MainWindowCallback;
    WindowClass.hInstance     = Instance;
    WindowClass.lpszClassName = "HandmadeHeroWindowClass";

    if (RegisterClass(&WindowClass)) {
        HWND Window = CreateWindowExA(0,
                                      WindowClass.lpszClassName,
                                      "HandmadeHeroWindowClass",
                                      WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                      CW_USEDEFAULT,
                                      CW_USEDEFAULT,
                                      CW_USEDEFAULT,
                                      CW_USEDEFAULT,
                                      0,
                                      0,
                                      Instance,
                                      0);
        if (Window) {
            HDC DeviceContext = GetDC(Window);

            // NOTE: Graphics test
            int XOffset = 0;
            int YOffset = 0;

            // NOTE: Sound test

            SoundOutput.SamplesPerSecond = 48000;
            // 48? .. 2 seconds ... dont remember Math
            SoundOutput.ToneHz     = 256;
            SoundOutput.ToneVolume = 1000;
            SoundOutput.WavePeriod =
                SoundOutput.SamplesPerSecond / SoundOutput.ToneHz;
            SoundOutput.BytesPerSample      = sizeof(int16) * 2;
            SoundOutput.SecondaryBufferSize =
                SoundOutput.SamplesPerSecond * SoundOutput.BytesPerSample;
            SoundOutput.LatencySampleCount = SoundOutput.SamplesPerSecond / 15;
            Win32InitDSound(Window,
                            SoundOutput.SamplesPerSecond,
                            SoundOutput.SecondaryBufferSize
                );
            Win32FillSoundBuffer(
                &SoundOutput,
                0,
                SoundOutput.LatencySampleCount * SoundOutput.BytesPerSample);
            GlobalSecondaryBuffer->Play(0, 0, DSBPLAY_LOOPING);
            // NOTE: (context1) this is usually not alloved by windows
            // unless you asked specifically for it
            // by this flag CS_OWNDC.. and we are not sharing context
            // with anyone

            GlobalRunning = true;

            LARGE_INTEGER LastCounter;
            QueryPerformanceCounter(&LastCounter);
            uint64 LastCycleCount = __rdtsc();

            while (GlobalRunning) {
                // int a = sizeof(LARGE_INTEGER);
                // LPCSTR b = "jkl" + a;
                // OutputDebugStringA(b);
                // sizeof(int8);

                MSG Message;
                // NOTE: if (PeekMessage(&Message, 0, 0, 0, PM_REMOVE)) {
                // we have a lot of messages ... if to while
                while (PeekMessage(&Message, 0, 0, 0, PM_REMOVE)) {
                    if (Message.message == WM_QUIT) {
                        GlobalRunning = false;
                    }
                    // NOTE: actually translating keycodes
                    TranslateMessage(&Message);
                    DispatchMessage(&Message);
                }

                for (DWORD ControllerIndex = 0;
                     ControllerIndex < XUSER_MAX_COUNT;
                     ControllerIndex++) {
                    XINPUT_STATE ControllerState;
                    if (XInputGetState(ControllerIndex, &ControllerState)
                        == ERROR_SUCCESS) {
                        // NOTE: this controller is plugedin
                        XINPUT_GAMEPAD *Pad = &ControllerState.Gamepad;
                        bool32 Up = (Pad->wButtons & XINPUT_GAMEPAD_DPAD_UP);
                        bool32 Down = (
                            Pad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN);
                        bool32 Left = (
                            Pad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT);
                        bool32 Right =
                            (Pad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT);
                        bool32 Start = (Pad->wButtons & XINPUT_GAMEPAD_START);
                        bool32 Back = (Pad->wButtons & XINPUT_GAMEPAD_BACK);
                        bool32 LeftShoulder =
                            (Pad->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER);
                        bool32 RithtShoulder =
                            (Pad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER);
                        bool32 AButton = (Pad->wButtons & XINPUT_GAMEPAD_A);
                        bool32 BButton = (Pad->wButtons & XINPUT_GAMEPAD_B);
                        bool32 XButton = (Pad->wButtons & XINPUT_GAMEPAD_X);
                        bool32 YButton = (Pad->wButtons & XINPUT_GAMEPAD_Y);

                        int16 StickX = Pad->sThumbLX;
                        int16 StickY = Pad->sThumbLY;

                        //something with deadzone -> look in xinput librrary what is deadzone
                        // XOffset += StickX>>12;
                        // YOffset += StickY>>12;

                        XOffset += StickX / 4096;
                        YOffset += StickY / 4096;

                        SoundOutput.ToneHz =
                            512 + (int) (256.0f * ((real32) StickX / 30000.0f));
                        SoundOutput.WavePeriod =
                            SoundOutput.SamplesPerSecond / SoundOutput.ToneHz;
                        if (AButton) {
                            ++YOffset;
                        }
                    }
                    else {
                        // NOTE: any other error... this controller is not
                        // available
                    }
                }

                // vibes
                XINPUT_VIBRATION Vib;
                Vib.wLeftMotorSpeed = 60000;
                XInputSetState(0, &Vib);

                GameUpdateAndRender();
                // NOTE: (context2)  and you have to instatianed context in
                // every loop HDC DeviceContext = GetDC(Window);
                RenderWeirdGradient(&GlobalBackBuffer, XOffset, YOffset);

                // DirectSound output test
                DWORD PlayCursor;
                DWORD WriteCursor;
                if (SUCCEEDED(GlobalSecondaryBuffer->GetCurrentPosition(
                    &PlayCursor, &WriteCursor))) {
                    DWORD BytesToLock = (SoundOutput.RunningSampleIndex
                                         * SoundOutput.BytesPerSample)
                                        % SoundOutput.SecondaryBufferSize;

                    //we want to be a 15 ctinu secundy of a second ahead
                    DWORD TargetCursor =
                        (PlayCursor + (
                             SoundOutput.LatencySampleCount * SoundOutput.
                             BytesPerSample)) %
                        SoundOutput.SecondaryBufferSize;
                    DWORD BytesToWrite;

                    if (BytesToLock > TargetCursor) {
                        BytesToWrite =
                            SoundOutput.SecondaryBufferSize - BytesToLock;
                        BytesToWrite += TargetCursor;
                    }
                    else {
                        BytesToWrite = TargetCursor - BytesToLock;
                    }
                    Win32FillSoundBuffer(
                        &SoundOutput,
                        BytesToLock,
                        BytesToWrite);
                }

                win32_window_dimension Dimension =
                    Win32GetWindowDimension(Window);
                Win32DisplayBufferInWindow(DeviceContext,
                                           Dimension.Width,
                                           Dimension.Height,
                                           &GlobalBackBuffer);
                // NOTE: (context3) and you dont have to release it
                // ReleaseDC(Window, DeviceContext);
                ++XOffset;

                uint64 EndCycleCount = __rdtsc();

                LARGE_INTEGER EndCounter;
                QueryPerformanceCounter(&EndCounter);

                uint64 CyclesElapsed  = EndCycleCount - LastCycleCount;
                int64  CounterElapsed =
                    EndCounter.QuadPart - LastCounter.QuadPart;
                int32 MSPerFrame = (int32) (
                    (1000 * CounterElapsed) / PerfCounterFrequency);
                int32 FPS  = PerfCounterFrequency / CounterElapsed;
                int32 MCPF = (int32) (CyclesElapsed / (1000 * 1000));
#if 0
                char Buffer[ 256 ];
                wsprintf(Buffer,
                         "Miliseconds pre frame: %dms/f, fps: %df/s, megacycles: %dmc/f\n",
                         MSPerFrame,
                         FPS,
                         MCPF);
                OutputDebugStringA(Buffer);
#endif
                LastCounter    = EndCounter;
                LastCycleCount = EndCycleCount;
            }
        }
        else {
            // TODO: logging
        }
    }
    else {
        // TODO: logging?
    }
    return 0;
}