#pragma once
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
    // Сохраняем только активный юнит и текущую текстуру на нём
    GLint prevTexture;
    GLint prevActiveTexture;

    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTexture);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActiveTexture);

    GLuint id;
    glGenTextures(1, &id);

    if (id)
    {
        glActiveTexture(GL_TEXTURE0);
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
    }

    // Восстанавливаем
    glActiveTexture(prevActiveTexture);
    glBindTexture(GL_TEXTURE_2D, prevTexture);

    return id;
}

GLuint ImageData::scaleTextureViaFBO(GLuint sourceTextureId, int srcWidth, int srcHeight, int targetWidth, int targetHeight)
{
    if (sourceTextureId == 0 || targetWidth <= 0 || targetHeight <= 0)
        return 0;

    // Сохраняем состояние
    GLint prevViewport[4];
    GLint prevFBO, prevTexture, prevActiveTexture;
    GLboolean prevBlendEnabled, prevScissorEnabled;
    GLint prevBlendSrc, prevBlendDst;
    GLfloat prevClearColor[4];
    GLint prevScissorBox[4];
    GLfloat prevProjectionMatrix[16];
    GLfloat prevModelviewMatrix[16];

    glGetIntegerv(GL_VIEWPORT, prevViewport);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFBO);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTexture);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActiveTexture);
    glGetBooleanv(GL_BLEND, &prevBlendEnabled);
    glGetBooleanv(GL_SCISSOR_TEST, &prevScissorEnabled);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &prevBlendSrc);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &prevBlendDst);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, prevClearColor);
    glGetIntegerv(GL_SCISSOR_BOX, prevScissorBox);
    glGetFloatv(GL_PROJECTION_MATRIX, prevProjectionMatrix);
    glGetFloatv(GL_MODELVIEW_MATRIX, prevModelviewMatrix);

    // Создаём новую текстуру
    GLuint newTextureId = 0;
    glGenTextures(1, &newTextureId);
    if (newTextureId == 0) return 0;

    glBindTexture(GL_TEXTURE_2D, newTextureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, targetWidth, targetHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    // Создаём FBO
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, newTextureId, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &newTextureId);

        // Восстанавливаем
        glBindFramebuffer(GL_FRAMEBUFFER, prevFBO);
        glActiveTexture(prevActiveTexture);
        glBindTexture(GL_TEXTURE_2D, prevTexture);
        if (prevBlendEnabled) glEnable(GL_BLEND); else glDisable(GL_BLEND);
        if (prevScissorEnabled) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
        glBlendFunc(prevBlendSrc, prevBlendDst);
        glClearColor(prevClearColor[0], prevClearColor[1], prevClearColor[2], prevClearColor[3]);
        glScissor(prevScissorBox[0], prevScissorBox[1], prevScissorBox[2], prevScissorBox[3]);
        glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
        glMatrixMode(GL_PROJECTION);
        glLoadMatrixf(prevProjectionMatrix);
        glMatrixMode(GL_MODELVIEW);
        glLoadMatrixf(prevModelviewMatrix);
        return 0;
    }

    // Очищаем
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Рендерим
    glViewport(0, 0, targetWidth, targetHeight);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sourceTextureId);
    glEnable(GL_TEXTURE_2D);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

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

    // Генерируем мипмапы
    glBindTexture(GL_TEXTURE_2D, newTextureId);
    glGenerateMipmap(GL_TEXTURE_2D);

    // Восстанавливаем ВСЁ
    glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
    glBindFramebuffer(GL_FRAMEBUFFER, prevFBO);
    glActiveTexture(prevActiveTexture);
    glBindTexture(GL_TEXTURE_2D, prevTexture);

    if (prevBlendEnabled) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (prevScissorEnabled) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);

    glBlendFunc(prevBlendSrc, prevBlendDst);
    glClearColor(prevClearColor[0], prevClearColor[1], prevClearColor[2], prevClearColor[3]);
    glScissor(prevScissorBox[0], prevScissorBox[1], prevScissorBox[2], prevScissorBox[3]);

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(prevProjectionMatrix);
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(prevModelviewMatrix);

    glDeleteFramebuffers(1, &fbo);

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
    saveString(buffer, tab, "path", _path);
    
    saveFloat(buffer, tab, "width", _width);
    saveFloat(buffer, tab, "height", _height);
    saveFloat(buffer, tab, "originalWidth", _originalWidth);
    saveFloat(buffer, tab, "originalHeight", _originalHeight);
    
    Data dt;
    int w = static_cast<int>(_width);
    int h = static_cast<int>(_height);
    size_t pixelSize = w * h * 4;
    dt.length((int)pixelSize);
    glBindTexture(GL_TEXTURE_2D, _textureId);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, dt.data());
    
    saveClass<Data>(buffer, tab, "data", dt, classes);
}

bool ImageData::loadFields(JSONData* data, LS2Array* classes)
{
    ustring path;
    loadString(path, data, "path");
    
    float width, height, origWidth, origHeight;
    if (!loadFloat(width, data, "width")) return false;
    if (!loadFloat(height, data, "height")) return false;
    
    loadFloat(origWidth, data, "originalWidth");
    loadFloat(origHeight, data, "originalHeight");
    
    Data dt;
    if (!loadClass<Data>(dt, data, "data", classes)) return false;
    
    if (!dt) return false;
    
    size_t expectedSize = static_cast<size_t>(static_cast<int>(width)) * static_cast<int>(height) * 4;
    
    if (dt.count() != expectedSize)
    {
        return false;
    }
    
    bool result = loadFromRawMemory((const unsigned char*)dt.data(), dt.count(), width, height);

    if (!result) return false;
    
    if (origWidth > 0.0f && origHeight > 0.0f)
    {
        _originalWidth = origWidth;
        _originalHeight = origHeight;
    }
    
    if (path.count() > 0) _path = path;
    return true;
}

bool ImageData::loadSystemIcon(const ustring& path, int size)
{
    // 1. Конвертируем ustring в wchar_t*
    std::string utf8Path = path.utf8();
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, NULL, 0);
    std::wstring wpath(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, &wpath[0], wlen);
    const wchar_t* winPath = wpath.c_str();

    // 2. Получаем иконку через Shell API
    SHFILEINFOW fileInfo = { 0 };
    UINT flags = SHGFI_ICON | SHGFI_SMALLICON;  // Запрашиваем иконку 16x16

    DWORD attribs = FILE_ATTRIBUTE_NORMAL;
    if (GetFileAttributesW(winPath) & FILE_ATTRIBUTE_DIRECTORY)
    {
        attribs = FILE_ATTRIBUTE_DIRECTORY;
        flags |= SHGFI_ADDOVERLAYS;  // Добавляем оверлеи для папок (например, значки расшаренных папок)
    }

    SHGetFileInfoW(winPath, attribs, &fileInfo, sizeof(fileInfo), flags);
    HICON hIcon = fileInfo.hIcon;

    if (!hIcon) return false;

    // 3. Получаем информацию об иконке
    ICONINFO iconInfo = { 0 };
    if (!GetIconInfo(hIcon, &iconInfo))
    {
        DestroyIcon(hIcon);
        return false;
    }

    // 4. Создаём 32-битный битмап для RGBA
    int width = size;
    int height = size;

    HDC hdc = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdc);

    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height;  // Отрицательная высота = верхняя строка первая
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    unsigned char* bits = nullptr;
    HBITMAP hBitmap32 = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void**)&bits, NULL, 0);

    if (!hBitmap32 || !bits)
    {
        DeleteDC(hdcMem);
        ReleaseDC(NULL, hdc);
        DeleteObject(iconInfo.hbmMask);
        if (iconInfo.hbmColor) DeleteObject(iconInfo.hbmColor);
        DestroyIcon(hIcon);
        return false;
    }

    // 5. Рисуем иконку в битмап
    HBITMAP hOldBmp = (HBITMAP)SelectObject(hdcMem, hBitmap32);

    // Заливаем прозрачным (альфа = 0)
    RECT rect = { 0, 0, width, height };
    HBRUSH brush = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(hdcMem, &rect, brush);
    DeleteObject(brush);

    // Отрисовка иконки с масштабированием до нужного размера
    DrawIconEx(hdcMem, 0, 0, hIcon, width, height, 0, NULL, DI_NORMAL);

    // 6. Копируем пиксели в буфер
    size_t pixelSize = width * height * 4;
    unsigned char* pixels = static_cast<unsigned char*>(malloc(pixelSize));
    if (!pixels)
    {
        SelectObject(hdcMem, hOldBmp);
        DeleteDC(hdcMem);
        ReleaseDC(NULL, hdc);
        DeleteObject(hBitmap32);
        DeleteObject(iconInfo.hbmMask);
        if (iconInfo.hbmColor) DeleteObject(iconInfo.hbmColor);
        DestroyIcon(hIcon);
        return false;
    }

    memcpy(pixels, bits, pixelSize);

    // 7. Очистка ресурсов
    SelectObject(hdcMem, hOldBmp);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdc);
    DeleteObject(hBitmap32);
    DeleteObject(iconInfo.hbmMask);
    if (iconInfo.hbmColor) DeleteObject(iconInfo.hbmColor);
    DestroyIcon(hIcon);

    // 8. Создаём текстуру из полученных пикселей
    GLuint newTextureId = createTextureFromPixels(pixels, width, height);
    ::free(pixels);

    if (!newTextureId) return false;

    // 9. Очищаем старые данные и устанавливаем новые
    freeTexture();

    _textureId = newTextureId;
    _width = static_cast<float>(width);
    _height = static_cast<float>(height);
    _originalWidth = static_cast<float>(width);   // Для иконки оригинальный размер = текущему
    _originalHeight = static_cast<float>(height);
    _path = path;
    _memorySize = pixelSize;
    _valid = true;

    return true;
}

namespace std 
{
    template<> struct hash<ustring>
    {
        size_t operator()(const ustring& key) const noexcept
        {
            const uint32_t* chars = key.data();
            size_t len = key.count();

            // Быстрый хеш (комбинация FNV-1a и XOR)
            size_t hash = 14695981039346656037ULL;  // FNV offset basis

            for (size_t i = 0; i < len; ++i)
            {
                hash ^= static_cast<size_t>(chars[i]);
                hash *= 1099511628211ULL;  // FNV prime
            }

            return hash;
        }
    };
}

class IconCache
{
public:
    explicit IconCache(size_t maxSize = 10000) : _maxSize(maxSize) {}
    virtual ~IconCache() { clear(); }

    // Получить иконку по пути (возвращает указатель на ImageData, который НЕ нужно удалять)
    ImageData* getIcon(const ustring& path, int iconSize = 16);

    // Очистить весь кэш
    void clear();

    // Получить текущий размер кэша
    size_t size() const { return _cache.size(); }

    // Изменить максимальный размер кэша
    void setMaxSize(size_t maxSize);

private:
    struct CacheEntry
    {
        ImageData* image = nullptr;
        std::list<ustring>::iterator lruIt;
    };

    size_t _maxSize;
    std::unordered_map<ustring, CacheEntry> _cache;
    std::list<ustring> _lruList;  // Список ключей в порядке использования (спереди - самые старые)

    void evictOldest();
};

ImageData* IconCache::getIcon(const ustring& path, int iconSize)
{
    // Ищем в кэше
    auto it = _cache.find(path);

    if (it != _cache.end())
    {
        // Нашли - перемещаем в конец (самый свежий)
        _lruList.splice(_lruList.end(), _lruList, it->second.lruIt);
        return it->second.image;
    }

    // Не нашли - загружаем новую иконку
    ImageData* newIcon = new ImageData(false);  // false = не глобальный объект

    if (!newIcon->loadSystemIcon(path, iconSize))
    {
        delete newIcon;
        return nullptr;
    }

    // Если превышен лимит - удаляем самую старую
    if (_cache.size() >= _maxSize)
    {
        evictOldest();
    }

    // Добавляем в кэш
    _lruList.push_back(path);
    auto lruIt = --_lruList.end();

    _cache.emplace(path, CacheEntry{ newIcon, lruIt });
    tagLink(newIcon);

    return newIcon;
}

void IconCache::clear()
{
    // Удаляем все ImageData объекты
    for (auto& pair : _cache) tagFree(pair.second.image);

    _cache.clear();
    _lruList.clear();
}

void IconCache::setMaxSize(size_t maxSize)
{
    _maxSize = maxSize;
    // Если новый лимит меньше текущего размера - удаляем лишние
    while (_cache.size() > _maxSize) evictOldest();
}

void IconCache::evictOldest()
{
    if (_lruList.empty()) return;

    // Самая старая - в начале списка
    ustring oldestPath = _lruList.front();
    _lruList.pop_front();

    auto it = _cache.find(oldestPath);
    if (it != _cache.end())
    {
        tagFree(it->second.image);
        _cache.erase(it);
    }
}

IconCache iconCache;