#include <cstdint>
#if !defined(HANDMADE_H)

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

struct game_offscreen_buffer {
    void *     Memory;
    int        Width;
    int        Height;
    int        Pitch;
};

//needs FOUR things keyboard input, bitmap buffer to output, sound buffer to output
//NOTE: if you need more info about cross-platform techniques, watch DAY11
internal void GameUpdateAndRender(game_offscreen_buffer *Buffer,
                                   int                    XOffset,
                                   int                    YOffset);

#define HANDMADE_H
#endif
