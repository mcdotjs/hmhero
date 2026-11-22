#include "handmade.h"

internal void RenderWeirdGradient(game_offscreen_buffer *Buffer,
                                  int                    XOffset,
                                  int                    YOffset)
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

internal void GameUpdateAndRender(game_offscreen_buffer *Buffer, int Blue, int Green)
{
    RenderWeirdGradient(Buffer, Blue, Green);
};
