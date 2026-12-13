#include "textures.h"

#include <array>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <GL/glu.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <cstring>
#endif

namespace {
GLuint uploadTexture(int width, int height, const unsigned char* pixels) {
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height, GL_RGB,
                      GL_UNSIGNED_BYTE, pixels);
    return texture;
}

#ifdef _WIN32
bool loadImageFile(const char* path, int& width, int& height,
                   std::vector<unsigned char>& pixels) {
    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(comResult) && comResult != RPC_E_CHANGED_MODE)
        return false;
    const bool uninitialize = SUCCEEDED(comResult);

    bool loaded = false;
    {
        using Microsoft::WRL::ComPtr;
        ComPtr<IWICImagingFactory> factory;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> converter;
        const std::wstring widePath(path, path + std::strlen(path));

        HRESULT result = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                          CLSCTX_INPROC_SERVER,
                                          IID_PPV_ARGS(factory.GetAddressOf()));
        if (SUCCEEDED(result))
            result = factory->CreateDecoderFromFilename(widePath.c_str(), nullptr,
                GENERIC_READ, WICDecodeMetadataCacheOnLoad, decoder.GetAddressOf());
        if (SUCCEEDED(result))
            result = decoder->GetFrame(0, frame.GetAddressOf());

        UINT imageWidth = 0, imageHeight = 0;
        if (SUCCEEDED(result))
            result = frame->GetSize(&imageWidth, &imageHeight);
        if (SUCCEEDED(result) && imageWidth > 0 && imageHeight > 0)
            result = factory->CreateFormatConverter(converter.GetAddressOf());
        if (SUCCEEDED(result))
            result = converter->Initialize(frame.Get(), GUID_WICPixelFormat24bppBGR,
                WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);

        if (SUCCEEDED(result) && imageWidth > 0 && imageHeight > 0) {
            const UINT stride = imageWidth * 3;
            const UINT bufferSize = stride * imageHeight;
            std::vector<unsigned char> bgr(bufferSize);
            result = converter->CopyPixels(nullptr, stride, bufferSize, bgr.data());
            if (SUCCEEDED(result)) {
                width = static_cast<int>(imageWidth);
                height = static_cast<int>(imageHeight);
                pixels.resize(bufferSize);
                for (UINT y = 0; y < imageHeight; ++y) {
                    for (UINT x = 0; x < imageWidth; ++x) {
                        const UINT source = (y * imageWidth + x) * 3;
                        const UINT target = ((imageHeight - 1 - y) * imageWidth + x) * 3;
                        pixels[target] = bgr[source + 2];
                        pixels[target + 1] = bgr[source + 1];
                        pixels[target + 2] = bgr[source];
                    }
                }
                loaded = true;
            }
        }
    }

    if (uninitialize)
        CoUninitialize();
    return loaded;
}
#endif

GLuint loadTexture(const char* path) {
    int width = 0, height = 0;
#ifdef _WIN32
    std::vector<unsigned char> imagePixels;
    if (loadImageFile(path, width, height, imagePixels))
        return uploadTexture(width, height, imagePixels.data());
#endif

    throw std::runtime_error(std::string("Cannot load texture (PNG or JPEG): ") + path);
}
}

std::array<GLuint, 4> loadTextures() {
    const std::array<const char*, 4> names{"cross", "cylinder", "star", "cone"};
    const std::array<const char*, 3> extensions{".png", ".jpg", ".jpeg"};
    std::array<GLuint, 4> textures{};
    for (int i = 0; i < 4; ++i) {
        bool loaded = false;
        for (const char* extension : extensions) {
            const std::string path = std::string("textures/") + names[i] + extension;
            std::ifstream candidate(path, std::ios::binary);
            if (!candidate)
                continue;

            textures[i] = loadTexture(path.c_str());
            loaded = true;
            break;
        }
        if (!loaded)
            throw std::runtime_error(std::string("No readable PNG or JPEG texture found for ") + names[i]);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    return textures;
}

void destroyTextures(const std::array<GLuint, 4>& textures) {
    glDeleteTextures(static_cast<GLsizei>(textures.size()), textures.data());
}

