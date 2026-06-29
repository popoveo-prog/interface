#pragma once

#include <vector>

#pragma warning(push, 0)
#pragma warning(disable: 4100)
#pragma warning(disable: 4189)
#pragma warning(disable: 4244)
#pragma warning(disable: 4456)
#pragma warning(disable: 4457)
#pragma warning(disable: 4701)
#pragma warning(disable: 4996)
#pragma warning(disable: 6262)

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif
#ifndef STB_IMAGE_RESIZE_IMPLEMENTATION
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize.h"
#endif

#pragma warning(pop)

#ifdef _WIN32
#include <windows.h>
#endif
#include <unordered_map>
#include <mutex>

class JSONData;
class LSArray;
class LS2Array;
class Data;

BEGIN(ImageData, public Linked)
protected:
    GLuint _textureId;
    float _width;
    float _height;
    float _originalWidth;
    float _originalHeight;
    ustring _path;
    size_t _memorySize;
    bool _valid;
    
    // === Internal methods ===
    std::vector<unsigned char> readFileToMemory(const ustring& path);
    bool getImageInfo(const ustring& path, int& width, int& height, int& channels);
    bool getImageInfoFromMemory(const unsigned char* data, size_t size, int& width, int& height, int& channels);
    unsigned char* loadPixelsFromMemory(const unsigned char* fileData, size_t fileSize, int targetWidth, int targetHeight, int& outWidth, int& outHeight);
    GLuint createTextureFromPixels(const unsigned char* pixels, int width, int height);
    static GLuint scaleTextureViaFBO(GLuint sourceTextureId, int srcWidth, int srcHeight, int targetWidth, int targetHeight);
    void freeTexture();
    void moveFrom(ImageData* src);
    
public:
    // === Constructors / Destructor ===
    ImageData(bool global = false);
    ImageData(const ustring& path, float width = -1, float height = -1, bool global = false);
    ImageData(const ImageData& other);
    ImageData(ImageData&& other) noexcept;
    virtual ~ImageData();
    
    // === Assignment operators ===
    ImageData& operator=(const ImageData& other);
    ImageData& operator=(ImageData&& other) noexcept;
    
    // === Main methods ===
    bool loadFromFile(const ustring& path, float targetWidth, float targetHeight);
    bool loadFromMemory(const unsigned char* imageData, size_t dataSize, float targetWidth, float targetHeight);
    bool loadFromRawMemory(const unsigned char* pixels, size_t pixelSize, float width, float height);
    ImageData* scale(float newWidth, float newHeight) const;
    ImageData* scale(Vector2F v) const { return scale(v.x, v.y); }
    ImageData* clone() const;
    
    // === Virtual methods ===
    virtual void copyFields(const void* x) override;
    virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
    virtual bool loadFields(JSONData* data, LS2Array* classes) override;
    
    // === Getters / Setters ===
    GLuint textureId() const { return _textureId; }
    
    float width() const { return _width; }
    void width(float w) { size(w, _height); }
    
    float height() const { return _height; }
    void height(float h) { size(_width, h); }
    
    float originalWidth() const { return _originalWidth; }
    float originalHeight() const { return _originalHeight; }
    
    const ustring& path() const { return _path; }
    void path(const ustring& p) { _path = p; }
    
    size_t memorySize() const { return _memorySize; }
    bool valid() const { return _valid; }
    
    bool isScaled() const { return (_width != _originalWidth || _height != _originalHeight); }
    bool isPropScaled() const
    {
        return (_originalWidth > 0.0f && _originalHeight > 0.0f) &&
               (_width * _originalHeight == _height * _originalWidth);
    }
    
    Vector2F size() const { return Vector2F(_width, _height); }
    void size(Vector2F s) { size(s.x, s.y); }
    void size(float x, float y);
    virtual bool loadSystemIcon(const ustring& path, int size = 16);
END(ImageData)
