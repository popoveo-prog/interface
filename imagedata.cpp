// ImageData.h
#pragma once

#include <vector>
#include "dim.hpp"

#pragma warning(push, 0)
#pragma warning(disable: 4100)
#pragma warning(disable: 4189)
#pragma warning(disable: 4244)
#pragma warning(disable: 4456)
#pragma warning(disable: 4457)
#pragma warning(disable: 4701)
#pragma warning(disable: 4996)
#pragma warning(disable: 6262)

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize.h"

#pragma warning(pop)

#ifdef _WIN32
#include <windows.h>
#endif

class JSONData;
class LSArray;
class LS2Array;
class Data;

class ImageData : public Linked
{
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
    ImageData* clone() const;
    
    // === Virtual methods ===
    virtual void copyFields(const void* x) override;
    virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
    virtual bool loadFields(JSONData* data, LS2Array* classes) override;
    virtual int classId() override { return 0; }
    virtual void* createInstance() const override { return new ImageData; }
    
    // === Getters / Setters ===
    GLuint textureId() const { return _textureId; }
    
    float width() const { return _width; }
    void width(float w);
    
    float height() const { return _height; }
    void height(float h);
    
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
    void size(Vector2F s);
    void size(float x, float y);
};

// ============================================================================
// Implementation
// ============================================================================

// === Constructors / Destructor ===

ImageData::ImageData(bool global) : Linked(global)
{
    _textureId = 0;
    _width = 0.0f;
    _height = 0.0f;
    _originalWidth = 0.0f;
    _originalHeight = 0.0f;
    _memorySize = 0;
    _valid = false;
}

ImageData::ImageData(const ustring& path, float width, float height, bool global) : Linked(global)
{
    _textureId = 0;
    _width = 0.0f;
    _height = 0.0f;
    _originalWidth = 0.0f;
    _originalHeight = 0.0f;
    _memorySize = 0;
    _valid = false;
    
    loadFromFile(path, width, height);
}

ImageData::ImageData(const ImageData& other) : Linked(other._global)
{
    _textureId = 0;
    _width = 0.0f;
    _height = 0.0f;
    _originalWidth = 0.0f;
    _originalHeight = 0.0f;
    _memorySize = 0;
    _valid = false;
    
    if (!other._valid)
        return;
    
    int srcWidth = static_cast<int>(other._width);
    int srcHeight = static_cast<int>(other._height);
    
    GLuint newTextureId = scaleTextureViaFBO(other._textureId, srcWidth, srcHeight, srcWidth, srcHeight);
    if (!newTextureId)
        return;
    
    _textureId = newTextureId;
    _width = other._width;
    _height = other._height;
    _originalWidth = other._originalWidth;
    _originalHeight = other._originalHeight;
    _path = other._path;
    _memorySize = other._memorySize;
    _valid = true;
}

ImageData::ImageData(ImageData&& other) noexcept : Linked(other._global)
{
    _textureId = other._textureId;
    _width = other._width;
    _height = other._height;
    _originalWidth = other._originalWidth;
    _originalHeight = other._originalHeight;
    _path = std::move(other._path);
    _memorySize = other._memorySize;
    _valid = other._valid;
    
    other._textureId = 0;
    other._valid = false;
}

ImageData::~ImageData()
{
    freeTexture();
}

// === Assignment operators ===

ImageData& ImageData::operator=(const ImageData& other)
{
    if (this == &other)
        return *this;
    
    freeTexture();
    
    if (!other._valid)
    {
        _valid = false;
        return *this;
    }
    
    int srcWidth = static_cast<int>(other._width);
    int srcHeight = static_cast<int>(other._height);
    
    GLuint newTextureId = scaleTextureViaFBO(other._textureId, srcWidth, srcHeight, srcWidth, srcHeight);
    if (!newTextureId)
    {
        _valid = false;
        return *this;
    }
    
    _textureId = newTextureId;
    _width = other._width;
    _height = other._height;
    _originalWidth = other._originalWidth;
    _originalHeight = other._originalHeight;
    _path = other._path;
    _memorySize = other._memorySize;
    _valid = true;
    
    return *this;
}

ImageData& ImageData::operator=(ImageData&& other) noexcept
{
    if (this == &other)
        return *this;
    
    freeTexture();
    
    _textureId = other._textureId;
    _width = other._width;
    _height = other._height;
    _originalWidth = other._originalWidth;
    _originalHeight = other._originalHeight;
    _path = std::move(other._path);
    _memorySize = other._memorySize;
    _valid = other._valid;
    
    other._textureId = 0;
    other._valid = false;
    
    return *this;
}

// === Internal methods ===

void ImageData::freeTexture()
{
    if (_textureId != 0)
    {
        glDeleteTextures(1, &_textureId);
        _textureId = 0;
    }
}

void ImageData::moveFrom(ImageData* src)
{
    if (!src || !src->_valid)
        return;
    
    freeTexture();
    
    _textureId = src->_textureId;
    _width = src->_width;
    _height = src->_height;
    _originalWidth = src->_originalWidth;
    _originalHeight = src->_originalHeight;
    _path.move(src->_path);
    _memorySize = src->_memorySize;
    _valid = src->_valid;
    
    src->_textureId = 0;
    src->_valid = false;
}

std::vector<unsigned char> ImageData::readFileToMemory(const ustring& path)
{
    std::string utf8Path = path.utf8();
    std::vector<unsigned char> result;
    
#ifdef _WIN32
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, NULL, 0);
    std::wstring wpath(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, &wpath[0], wlen);
    
    std::ifstream file(wpath, std::ios::binary | std::ios::ate);
    if (!file.is_open())
        return result;
    
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    result.resize(static_cast<size_t>(size));
    
    if (!file.read(reinterpret_cast<char*>(result.data()), size))
        result.clear();
    
    file.close();
#else
    std::ifstream file(utf8Path, std::ios::binary | std::ios::ate);
    if (!file.is_open())
        return result;
    
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    result.resize(static_cast<size_t>(size));
    
    if (!file.read(reinterpret_cast<char*>(result.data()), size))
        result.clear();
    
    file.close();
#endif
    
    return result;
}

bool ImageData::getImageInfo(const ustring& path, int& width, int& height, int& channels)
{
    std::vector<unsigned char> fileData = readFileToMemory(path);
    if (fileData.empty())
        return false;
    
    return getImageInfoFromMemory(fileData.data(), fileData.size(), width, height, channels);
}

bool ImageData::getImageInfoFromMemory(const unsigned char* data, size_t size, int& width, int& height, int& channels)
{
    return stbi_info_from_memory(data, static_cast<int>(size), &width, &height, &channels) != 0;
}

unsigned char* ImageData::loadPixelsFromMemory(const unsigned char* fileData, size_t fileSize, int targetWidth, int targetHeight, int& outWidth, int& outHeight)
{
    int origWidth, origHeight, channels;
    unsigned char* data = stbi_load_from_memory(fileData, static_cast<int>(fileSize), &origWidth, &origHeight, &channels, 4);
    
    if (!data)
        return nullptr;
    
    int finalWidth = targetWidth;
    int finalHeight = targetHeight;
    
    if (finalWidth <= 0 && finalHeight <= 0)
    {
        finalWidth = origWidth;
        finalHeight = origHeight;
    }
    else if (finalWidth > 0 && finalHeight <= 0)
        finalHeight = static_cast<int>(static_cast<float>(origHeight) * finalWidth / static_cast<float>(origWidth));
    else if (finalWidth <= 0 && finalHeight > 0)
        finalWidth = static_cast<int>(static_cast<float>(origWidth) * finalHeight / static_cast<float>(origHeight));
    
    outWidth = finalWidth;
    outHeight = finalHeight;
    
    if (finalWidth == origWidth && finalHeight == origHeight)
        return data;
    
    unsigned char* resized = static_cast<unsigned char*>(malloc(finalWidth * finalHeight * 4));
    if (!resized)
    {
        stbi_image_free(data);
        return nullptr;
    }
    
    if (!stbir_resize_uint8(data, origWidth, origHeight, 0, resized, finalWidth, finalHeight, 0, 4))
    {
        ::free(resized);
        stbi_image_free(data);
        return nullptr;
    }
    
    stbi_image_free(data);
    return resized;
}

GLuint ImageData::createTextureFromPixels(const unsigned char* pixels, int width, int height)
{
    GLuint id;
    glGenTextures(1, &id);
    
    if (!id)
        return 0;
    
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    
#ifdef GL_EXT_texture_filter_anisotropic
    GLfloat maxAnisotropy = 0.0f;
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
    if (maxAnisotropy > 1.0f)
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAnisotropy);
#endif
    
    return id;
}

GLuint ImageData::scaleTextureViaFBO(GLuint sourceTextureId, int srcWidth, int srcHeight, int targetWidth, int targetHeight)
{
    GLuint newTextureId;
    glGenTextures(1, &newTextureId);
    
    if (!newTextureId)
        return 0;
    
    glBindTexture(GL_TEXTURE_2D, newTextureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, targetWidth, targetHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, newTextureId, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &newTextureId);
        return 0;
    }
    
    GLint prevViewport[4];
    glGetIntegerv(GL_VIEWPORT, prevViewport);
    GLint prevFBO;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFBO);
    
    glViewport(0, 0, targetWidth, targetHeight);
    
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, sourceTextureId);
    
    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 0.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, 0.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 1.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, 1.0f);
    glEnd();
    
    glDisable(GL_TEXTURE_2D);
    
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    
    glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
    glBindFramebuffer(GL_FRAMEBUFFER, prevFBO);
    glDeleteFramebuffers(1, &fbo);
    
    glBindTexture(GL_TEXTURE_2D, newTextureId);
    glGenerateMipmap(GL_TEXTURE_2D);
    
#ifdef GL_EXT_texture_filter_anisotropic
    GLfloat maxAnisotropy = 0.0f;
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
    if (maxAnisotropy > 1.0f)
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAnisotropy);
#endif
    
    return newTextureId;
}

// === Main methods ===

bool ImageData::loadFromFile(const ustring& path, float targetWidth, float targetHeight)
{
    std::vector<unsigned char> fileData = readFileToMemory(path);
    if (fileData.empty())
        return false;
    
    return loadFromMemory(fileData.data(), fileData.size(), targetWidth, targetHeight);
}

bool ImageData::loadFromMemory(const unsigned char* imageData, size_t dataSize, float targetWidth, float targetHeight)
{
    int targetW = static_cast<int>(targetWidth);
    int targetH = static_cast<int>(targetHeight);
    
    int loadedWidth, loadedHeight;
    unsigned char* pixels = loadPixelsFromMemory(imageData, dataSize, targetW, targetH, loadedWidth, loadedHeight);
    if (!pixels)
        return false;
    
    int origWidth, origHeight, channels;
    if (!getImageInfoFromMemory(imageData, dataSize, origWidth, origHeight, channels))
    {
        if (pixels != imageData)
            ::free(pixels);
        return false;
    }
    
    GLuint newTextureId = createTextureFromPixels(pixels, loadedWidth, loadedHeight);
    
    if (pixels != imageData)
        ::free(pixels);
    
    if (!newTextureId)
        return false;
    
    freeTexture();
    
    _textureId = newTextureId;
    _width = static_cast<float>(loadedWidth);
    _height = static_cast<float>(loadedHeight);
    _originalWidth = static_cast<float>(origWidth);
    _originalHeight = static_cast<float>(origHeight);
    _memorySize = static_cast<size_t>(loadedWidth) * loadedHeight * 4;
    _valid = true;
    
    return true;
}

bool ImageData::loadFromRawMemory(const unsigned char* pixels, size_t pixelSize, float width, float height)
{
    int w = static_cast<int>(width);
    int h = static_cast<int>(height);
    
    if (!pixels || pixelSize != static_cast<size_t>(w * h * 4))
        return false;
    
    GLuint newTextureId = createTextureFromPixels(pixels, w, h);
    if (!newTextureId)
        return false;
    
    freeTexture();
    
    _textureId = newTextureId;
    _width = width;
    _height = height;
    _originalWidth = width;
    _originalHeight = height;
    _memorySize = pixelSize;
    _valid = true;
    
    return true;
}

ImageData* ImageData::scale(float newWidth, float newHeight) const
{
    if (!_valid)
        return nullptr;
    
    if (newWidth <= 0.0f && newHeight <= 0.0f) return new ImageData(*this);
    
    int targetW = static_cast<int>(newWidth);
    int targetH = static_cast<int>(newHeight);
    
    if (targetW > 0 && targetH <= 0)
        targetH = static_cast<int>(static_cast<float>(targetW) * _originalHeight / _originalWidth);
    else if (targetW <= 0 && targetH > 0)
        targetW = static_cast<int>(static_cast<float>(targetH) * _originalWidth / _originalHeight);
    
    int srcWidth = static_cast<int>(_width);
    int srcHeight = static_cast<int>(_height);
    
    GLuint newTextureId = scaleTextureViaFBO(_textureId, srcWidth, srcHeight, targetW, targetH);
    if (!newTextureId)
        return nullptr;
    
    ImageData* result = new ImageData(_global);
    
    result->_textureId = newTextureId;
    result->_width = static_cast<float>(targetW);
    result->_height = static_cast<float>(targetH);
    result->_originalWidth = _originalWidth;
    result->_originalHeight = _originalHeight;
    result->_path = _path;
    result->_memorySize = static_cast<size_t>(targetW) * targetH * 4;
    result->_valid = true;
    
    return result;
}

ImageData* ImageData::clone() const
{
    return new ImageData(*this);
}

// === Setters ===

void ImageData::width(float w)
{
    if (w <= 0.0f)
        return;
    
    ImageData* scaled = scale(w, _height);
    if (!scaled)
        return;
    
    moveFrom(scaled);
    scaled->free();
}

void ImageData::height(float h)
{
    if (h <= 0.0f)
        return;
    
    ImageData* scaled = scale(_width, h);
    if (!scaled)
        return;
    
    moveFrom(scaled);
    scaled->free();
}

void ImageData::size(Vector2F s)
{
    if (s.x <= 0.0f && s.y <= 0.0f)
        return;
    
    ImageData* scaled = scale(s.x, s.y);
    if (!scaled)
        return;
    
    moveFrom(scaled);
    scaled->free();
}

void ImageData::size(float x, float y)
{
    if (x <= 0.0f && y <= 0.0f)
        return;
    
    ImageData* scaled = scale(x, y);
    if (!scaled)
        return;
    
    moveFrom(scaled);
    scaled->free();
}

// === Virtual methods ===

void ImageData::copyFields(const void* x)
{
    const ImageData* src = static_cast<const ImageData*>(x);
    if (src == this)
        return;
    
    freeTexture();
    
    if (!src->_valid)
    {
        _valid = false;
        return;
    }
    
    int srcWidth = static_cast<int>(src->_width);
    int srcHeight = static_cast<int>(src->_height);
    
    GLuint newTextureId = scaleTextureViaFBO(src->_textureId, srcWidth, srcHeight, srcWidth, srcHeight);
    if (!newTextureId)
    {
        _valid = false;
        return;
    }
    
    _textureId = newTextureId;
    _width = src->_width;
    _height = src->_height;
    _originalWidth = src->_originalWidth;
    _originalHeight = src->_originalHeight;
    _path = src->_path;
    _memorySize = src->_memorySize;
    _valid = true;
}

void ImageData::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
    if (_path.count() > 0)
        saveString(buffer, tab, "path", _path);
    
    saveFloat(buffer, tab, "width", _width);
    saveFloat(buffer, tab, "height", _height);
    saveFloat(buffer, tab, "originalWidth", _originalWidth);
    saveFloat(buffer, tab, "originalHeight", _originalHeight);
    
    Data* dt = new Data();
    int w = static_cast<int>(_width);
    int h = static_cast<int>(_height);
    size_t pixelSize = w * h * 4;
    dt->length((int)pixelSize);
    glBindTexture(GL_TEXTURE_2D, _textureId);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, dt->data());
    
    saveClass<Data*>(buffer, tab, "data", dt, classes);
    dt->free();
}

bool ImageData::loadFields(JSONData* data, LS2Array* classes)
{
    ustring path;
    loadString(path, data, "path");
    
    float width, height, origWidth, origHeight;
    if (!loadFloat(width, data, "width"))
        return false;
    if (!loadFloat(height, data, "height"))
        return false;
    
    loadFloat(origWidth, data, "originalWidth");
    loadFloat(origHeight, data, "originalHeight");
    
    Data* dt = nullptr;
    if (!loadClass<Data*>(dt, data, "data", classes))
        return false;
    
    if (!dt)
        return false;
    
    size_t expectedSize = static_cast<size_t>(static_cast<int>(width)) * static_cast<int>(height) * 4;
    
    if (dt->count() != expectedSize)
    {
        dt->free();
        return false;
    }
    
    bool result = loadFromRawMemory((const unsigned char*)dt->data(), dt->count(), width, height);
    dt->free();

    if (!result)
        return false;
    
    if (origWidth > 0.0f && origHeight > 0.0f)
    {
        _originalWidth = origWidth;
        _originalHeight = origHeight;
    }
    
    if (path.count() > 0)
        _path = path;
    
    return true;
}