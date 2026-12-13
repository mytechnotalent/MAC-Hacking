#ifndef EMBEDDED_ASSETS_H
#define EMBEDDED_ASSETS_H

#include "raylib.h"
#include "assets_data.h"

inline Texture2D LoadEmbeddedTexture(const unsigned char *data, unsigned int len)
{
    Image image = LoadImageFromMemory(".png", data, (int)len);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    return texture;
}

#endif
