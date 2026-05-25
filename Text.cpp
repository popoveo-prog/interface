#ifndef TEXT_RENDERER_H
#define TEXT_RENDERER_H

#include <map>
#include <memory>
#include "freetype.h"

enum FontStyle
{
    Normal = 0,
    Bold = 1 << 0,
    Italic = 1 << 1,
    Underline = 1 << 2,
    Strikeout = 1 << 3
};

struct FontCharacter
{
    GLuint textureID;
    int width;
    int height;
    int bearingX;
    int bearingY;
    unsigned int advance;
};

class FontFace
{
private:
    mutable std::map<uint32_t, FontCharacter> _characters;
    int _fontSize;
    int _lineHeight;
    int _maxAscender;
    int _maxDescender;
    FT_Face _face;
    ustring _fontPath;
    int _style;

    static FT_Library _ftLibrary;
    static bool _ftInitialized;

    const FontCharacter* loadCharacter(uint32_t charCode) const;

public:
    FontFace() : _fontSize(0), _lineHeight(0), _maxAscender(0), _maxDescender(0), _face(nullptr), _style(0) {}
    ~FontFace();

    static bool initializeFreeType();
    static void shutdownFreeType();

    bool loadWithStyle(const ustring& fontPath, int fontSize, int style);
    const FontCharacter* getCharacter(uint32_t charCode) const;
    int lineHeight() const { return _lineHeight; }
    int maxAscender() const { return _maxAscender; }
    int maxDescender() const { return _maxDescender; }
};

class TextRenderer
{
private:
    static std::map<ustring, std::shared_ptr<FontFace>> _fontCache;

    GLWindow* _window;

    ustring makeCacheKey(const ustring& fontName, int fontSize, int style)
    {
        // В ключ включаем только italic, так как только он влияет на загрузку шрифта
        int cacheStyle = style & FontStyle::Italic; // только italic имеет значение
        return fontName + "_" + fontSize + "_" + cacheStyle;
    }

public:
    TextRenderer(GLWindow* window);
    ~TextRenderer();

    bool initialize();

    float drawText(const ustring& text, float x, float y,
        const ustring& fontName, int fontSize,
        const RGBAColor& color, int style = FontStyle::Normal, RectF clip = ERectF);

    RectF symbolRect(const ustring& text, float x, float y,
        const ustring& fontName, int fontSize,
        int style, int symbolIndex);

    RectF symbolRect(Uint32 symbol, float x, float y,
        const ustring& fontName, int fontSize,
        int style);

    RectF textRect(const ustring& text, float x, float y,
        const ustring& fontName, int fontSize,
        int style = FontStyle::Normal);

    float drawChar(uint32_t c, float x, float y,
        const ustring& fontName, int fontSize,
        const RGBAColor& color, int style);

    float lineHeight(const ustring& fontName, int fontSize, int style);

protected:
    std::shared_ptr<FontFace> getFontFace(const ustring& fontName, int fontSize, int style);
    void renderGlyph(const FontCharacter* ch, float x, float y, const RGBAColor& color) const;
    void renderHorizontalLine(float x, float y, float width, const RGBAColor& color, float underlineHeight);
    float underLineLength(int fontSize) 
    { 
        float h = (float)round(fontSize / 8);
        return h < 1 ? 1.0f : h;
    }
};

FT_Library FontFace::_ftLibrary = nullptr;
bool FontFace::_ftInitialized = false;

bool FontFace::initializeFreeType()
{
    if (!_ftInitialized) if (FT_Init_FreeType(&_ftLibrary) == 0) _ftInitialized = true;
    return _ftInitialized;
}

void FontFace::shutdownFreeType()
{
    if (_ftInitialized)
    {
        FT_Done_FreeType(_ftLibrary);
        _ftLibrary = nullptr;
        _ftInitialized = false;
    }
}

FontFace::~FontFace()
{
    for (auto& pair : _characters) glDeleteTextures(1, &pair.second.textureID);
    if (_face && _ftInitialized) 
    {
        FT_Done_Face(_face);
        _face = nullptr;
    }
}

bool FontFace::loadWithStyle(const ustring& fontPath, int fontSize, int style)
{
    if (!_ftInitialized && !initializeFreeType()) return false;

    if (_face && _ftInitialized)
    {
        FT_Done_Face(_face);
        _face = nullptr;
    }

    if (FT_New_Face(_ftLibrary, fontPath.utf8().c_str(), 0, &_face)) return false;

    _fontPath = fontPath;
    _style = style;

    if (style & FontStyle::Italic)
    {
        FT_Matrix italic_matrix = { 0x10000, 0x06000, 0x00000, 0x10000 };
        FT_Set_Transform(_face, &italic_matrix, nullptr);
    }

    FT_Set_Pixel_Sizes(_face, 0, fontSize);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    FT_Load_Char(_face, 'Щ', FT_LOAD_NO_BITMAP | FT_LOAD_NO_HINTING);

    _fontSize = fontSize;
    _lineHeight = (_face->bbox.yMax - _face->bbox.yMin) * _fontSize / _face->units_per_EM;
    _maxAscender = _face->size->metrics.ascender >> 6;
    _maxDescender = _face->size->metrics.descender >> 6;

    return true;
}

#include <ft2build.h>
#include FT_FREETYPE_H

const FontCharacter* FontFace::loadCharacter(uint32_t charCode) const
{
    // 1. Проверяем кэш
    auto it = _characters.find(charCode);
    if (it != _characters.end()) return &it->second;

    // 2. Получаем индекс глифа
    FT_UInt glyphIndex = FT_Get_Char_Index(_face, charCode);
    if (glyphIndex == 0 && charCode != '?') {
        return loadCharacter('?');
    }

    // 3. Узнаем эталонный Advance (ширина символа 'A' для моноширинности)
    static long standardAdvance = 0;
    if (standardAdvance == 0) {
        // Загружаем 'A' без трансформаций, чтобы вычислить шаг сетки
        FT_Set_Transform(_face, nullptr, nullptr);
        if (!FT_Load_Char(_face, 'A', FT_LOAD_DEFAULT)) {
            standardAdvance = _face->glyph->advance.x;
        }
    }

    // 4. Предварительная загрузка для проверки ширины
    // Сбрасываем трансформацию перед проверкой
    FT_Set_Transform(_face, nullptr, nullptr);
    if (FT_Load_Glyph(_face, glyphIndex, FT_LOAD_NO_BITMAP)) return nullptr;

    // Если символ шире эталона более чем на 10%, считаем его "широким"
    bool isWide = (_face->glyph->advance.x > standardAdvance * 1.1);

    if (isWide) {
        // 1. Вычисляем коэффициент сжатия по высоте
        // Нам нужно знать высоту стандартного символа (например, 'H' или 'A')
        static int standardHeight = 0;
        if (standardHeight == 0) {
            FT_Load_Char(_face, 'H', FT_LOAD_DEFAULT);
            standardHeight = _face->glyph->bitmap.rows;
            if (standardHeight == 0) standardHeight = 16; // Фолбэк
        }

        // 2. Настраиваем матрицу (сжимаем и X, и Y)
        FT_Matrix matrix;
        matrix.xx = (FT_Fixed)(0.5 * 0x10000L); // Сжать по ширине в 2 раза
        matrix.xy = 0;
        matrix.yx = 0;
        matrix.yy = (FT_Fixed)(0.7 * 0x10000L); // Сжать по высоте (подберите 0.6 - 0.8)

        FT_Set_Transform(_face, &matrix, nullptr);
    }
    else {
        // Для обычных символов трансформация не нужна
        FT_Set_Transform(_face, nullptr, nullptr);
    }

    // 5. Рендерим глиф в битмап
    if (FT_Load_Glyph(_face, glyphIndex, FT_LOAD_RENDER)) return nullptr;

    // 6. Создаем текстуру OpenGL
    FontCharacter character = {};
    glGenTextures(1, &character.textureID);
    glBindTexture(GL_TEXTURE_2D, character.textureID);

    // Важно: так как ширина битмапа может быть не кратна 4 байтам,
    // устанавливаем выравнивание в 1 байт, иначе текст "поплывет" или исчезнет
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    if (_face->glyph->bitmap.buffer && _face->glyph->bitmap.width > 0)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA,
            _face->glyph->bitmap.width,
            _face->glyph->bitmap.rows,
            0, GL_ALPHA, GL_UNSIGNED_BYTE,
            _face->glyph->bitmap.buffer);
    }
    else
    {
        // Создаем пустую текстуру для невидимых символов (пробелов)
        GLubyte dummy = 0;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 1, 1, 0, GL_ALPHA, GL_UNSIGNED_BYTE, &dummy);
    }

    // Настройки фильтрации
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // 7. Сохраняем метрики
    character.width = _face->glyph->bitmap.width;
    character.height = _face->glyph->bitmap.rows;
    character.bearingX = _face->glyph->bitmap_left;
    character.bearingY = _face->glyph->bitmap_top;

    // Принудительно устанавливаем шаг сетки: 
    // для широких символов — стандартный, для остальных — родной
    character.advance = (isWide) ? standardAdvance : _face->glyph->advance.x;

    _characters[charCode] = character;
    return &_characters[charCode];
}

//const FontCharacter* FontFace::loadCharacter(uint32_t charCode) const
//{
//    auto it = _characters.find(charCode);
//    if (it != _characters.end()) return &it->second;
//
//    if (FT_Load_Char(_face, charCode, FT_LOAD_RENDER))
//    {
//        if (FT_Load_Char(_face, '?', FT_LOAD_RENDER)) return nullptr;
//    }
//
//    FontCharacter character = {};
//    glGenTextures(1, &character.textureID);
//    glBindTexture(GL_TEXTURE_2D, character.textureID);
//
//    if (_face->glyph->bitmap.width > 0 && _face->glyph->bitmap.rows > 0)
//    {
//        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA,
//            _face->glyph->bitmap.width, _face->glyph->bitmap.rows,
//            0, GL_ALPHA, GL_UNSIGNED_BYTE, _face->glyph->bitmap.buffer);
//    }
//    else
//    {
//        GLubyte dummy = 255;
//        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 1, 1, 0, GL_ALPHA, GL_UNSIGNED_BYTE, &dummy);
//    }
//
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
//    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
//
//    character.width = _face->glyph->bitmap.width;
//    character.height = _face->glyph->bitmap.rows;
//    character.bearingX = _face->glyph->bitmap_left;
//    character.bearingY = _face->glyph->bitmap_top;
//    character.advance = _face->glyph->advance.x;
//
//    _characters[charCode] = character;
//    return &_characters[charCode];
//}

const FontCharacter* FontFace::getCharacter(uint32_t charCode) const
{
    return loadCharacter(charCode);
}

std::map<ustring, std::shared_ptr<FontFace>> TextRenderer::_fontCache;

TextRenderer::TextRenderer(GLWindow* window) : _window(window) 
{
    initialize();
}

TextRenderer::~TextRenderer()
{
    FontFace::shutdownFreeType();
}

bool TextRenderer::initialize()
{
    return FontFace::initializeFreeType();
}

std::shared_ptr<FontFace> TextRenderer::getFontFace(const ustring& fontName, int fontSize, int style)
{
    ustring key = makeCacheKey(fontName, fontSize, style);
    auto it = _fontCache.find(key);
    if (it != _fontCache.end()) return it->second;

    auto fontFace = std::make_shared<FontFace>();
    if (fontFace->loadWithStyle(fontName, fontSize, style))
    {
        _fontCache[key] = fontFace;
        return fontFace;
    }

    return nullptr;
}

void TextRenderer::renderGlyph(const FontCharacter* ch, float x, float y, const RGBAColor& color) const
{
    float xpos = x + ch->bearingX;
    float ypos = y + (ch->bearingY - ch->height);
    float w = (float)ch->width;
    float h = (float)ch->height;

    glBindTexture(GL_TEXTURE_2D, ch->textureID);

    glBegin(GL_TRIANGLES);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos, ypos + h);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(xpos, ypos);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w, ypos);

    glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos, ypos + h);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w, ypos);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(xpos + w, ypos + h);
    glEnd();
}

void TextRenderer::renderHorizontalLine(float x, float y, float width, const RGBAColor& color, float underlineHeight)
{
    float underlineY = y;

    glDisable(GL_TEXTURE_2D);
    glColor4ub(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
    glVertex2f(x, underlineY);
    glVertex2f(x + width, underlineY);
    glVertex2f(x + width, underlineY + underlineHeight);
    glVertex2f(x, underlineY + underlineHeight);
    glEnd();
    glEnable(GL_TEXTURE_2D);
}

float TextRenderer::drawText(const ustring& text, float x, float y,
    const ustring& fontName, int fontSize,
    const RGBAColor& color, int style, RectF clip)
{
    int cc = text.count();
    if (!cc) return x;
    bool isClip = (bool)clip;
    float l1 = lineHeight(fontName, fontSize, style);
    if (isClip && (y + l1 - 1 < clip.y0 || y > clip.y1)) return x;

    auto fontFace = getFontFace(fontName, fontSize, style);
    if (!fontFace) return x;

    float startX = x;
    float currentX = x;
    float ll = underLineLength(fontSize), l2 = ll / 2;
    l2 = l2 >= 1 ? l2 : 1;
    float kl = fontSize >= 12 ? 3 * ll : ll;
    float hh = l1 - 1 - kl;
    float baselineY = y + hh;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);

    for (int i = 0, ctab = sTab.count(), k = 0; i < cc; i++)
    {
        uint32_t c = text.at(i), ct = c;
        if (c == '\t') ct = sTab.at(k);
        const FontCharacter* ch = fontFace->getCharacter(ct);
        if (!ch) continue;

        float w = (float)ch->width;
        float h = (float)ch->height;

        float xpos = currentX + ch->bearingX;
        float ypos = baselineY - ch->bearingY + l2;

        bool needDraw = true;
        if (isClip)
        {
            if (currentX < clip.x0) needDraw = false;
            if (currentX > clip.x1)
            {
                glBindTexture(GL_TEXTURE_2D, 0);
                glDisable(GL_TEXTURE_2D);
                return clip.x1;
            }
        }

        if (needDraw)
        {
            glColor4ub(color.r, color.g, color.b, color.a);
            glBindTexture(GL_TEXTURE_2D, ch->textureID);

            glBegin(GL_TRIANGLES);
            glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos, ypos + h);
            glTexCoord2f(0.0f, 0.0f); glVertex2f(xpos, ypos);
            glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w, ypos);

            glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos, ypos + h);
            glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w, ypos);
            glTexCoord2f(1.0f, 1.0f); glVertex2f(xpos + w, ypos + h);
            glEnd();

            if (style & FontStyle::Bold)
            {
                for (int i = 1; i <= l2; i++)
                {
                    glBegin(GL_TRIANGLES);
                    glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos + i, ypos + h);
                    glTexCoord2f(0.0f, 0.0f); glVertex2f(xpos + i, ypos);
                    glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w + i, ypos);

                    glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos + i, ypos + h);
                    glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w + i, ypos);
                    glTexCoord2f(1.0f, 1.0f); glVertex2f(xpos + w + i, ypos + h);
                    glEnd();

                }
                currentX += l2;
            }
        }
        else
        {
            if (style & FontStyle::Bold) currentX += l2;
        }

        currentX += (ch->advance >> 6);
        if (c == '\t')
        {
            k++;
            if (k < ctab) i--;
            else k = 0;
        }
    }

    if (style & FontStyle::Underline)
    {
        float width = currentX - startX;
        renderHorizontalLine(startX, baselineY + kl - 1, width, color, ll);
    }

    if (style & FontStyle::Strikeout)
    {
        float width = currentX - startX;
        renderHorizontalLine(startX, baselineY - hh / 4 - ll - 1, width, color, ll);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);

    return currentX;
}

RectF TextRenderer::textRect(const ustring& text, float x, float y,
    const ustring& fontName, int fontSize,
    int style)
{
    int cc = text.count();
    if (!cc) return RectF(x, y, x - 1, y + lineHeight(fontName, fontSize, style) - 1);

    auto fontFace = getFontFace(fontName, fontSize, style);
    if (!fontFace) return ERectF;

    float ll = underLineLength(fontSize), l2 = ll / 2;
    l2 = l2 >= 1 ? l2 : 1;
    float currentX = x;
    for (int i = 0, cc = text.count(), ctab = sTab.count(), k = 0; i < cc; i++)
    {
        uint32_t c = text.at(i), ct = c;
        if (c == '\t') ct = sTab.at(k);
        const FontCharacter* ch = fontFace->getCharacter(ct);
        if (!ch) continue;
        currentX += (ch->advance >> 6);
        if (style & FontStyle::Bold) currentX += l2;
        if (c == '\t')
        {
            k++;
            if (k < ctab) i--;
            else k = 0;
        }
    }

    if (currentX > x) currentX--;

    return RectF(x, y, currentX, y + lineHeight(fontName, fontSize, style) - 1);
}

RectF TextRenderer::symbolRect(const ustring& text, float x, float y,
                                 const ustring& fontName, int fontSize,
                                 int style, int symbolIndex)
{
    auto fontFace = getFontFace(fontName, fontSize, style);
    if (!fontFace || symbolIndex < 0 || symbolIndex >= text.count()) return ERectF;
    
    float currentX = x;
    float ll = underLineLength(fontSize), l2 = ll / 2;
    l2 = l2 >= 1 ? l2 : 1;

    for (int i = 0, cc = text.count(), ctab = sTab.count(), k = 0; i < cc; i++)
    {
        uint32_t c = text.at(i), ct = c;
        if (c == '\t') ct = sTab.at(k);
        const FontCharacter* ch = fontFace->getCharacter(ct);
        if (!ch) continue;
        
        currentX += (ch->advance >> 6);
        if (style & FontStyle::Bold) currentX += l2;

        if (c == '\t')
        {
            k++;
            if (k < ctab) i--;
            else
            {
                if (i == symbolIndex) break;
                k = 0;
            }
        }
        else if (i == symbolIndex) break;
    }

    if (currentX > x) currentX--;

    return RectF(x, y, currentX, y + lineHeight(fontName, fontSize, style) - 1);
}

RectF TextRenderer::symbolRect(Uint32 symbol, float x, float y,
    const ustring& fontName, int fontSize,
    int style)
{
    if (symbol == '\t') return textRect(sTab, x, y, fontName, fontSize, style);
    auto fontFace = getFontFace(fontName, fontSize, style);
    if (!fontFace) return ERectF;

    float currentX = x;
    float ll = underLineLength(fontSize), l2 = ll / 2;
    l2 = l2 >= 1 ? l2 : 1;

    const FontCharacter* ch = fontFace->getCharacter(symbol);
    if (ch)
    {
        currentX += (ch->advance >> 6);
        if (style & FontStyle::Bold) currentX += l2;
    }

    if (currentX > x) currentX--;

    return RectF(x, y, currentX, y + lineHeight(fontName, fontSize, style) - 1);
}

float TextRenderer::lineHeight(const ustring& fontName, int fontSize, int style)
{
    auto fontFace = getFontFace(fontName, fontSize, style);
    if (!fontFace) return (float)fontSize + 1;

    return (float)fontFace->lineHeight();
}

float TextRenderer::drawChar(uint32_t c, float x, float y,
    const ustring& fontName, int fontSize,
    const RGBAColor& color, int style)
{
    if (c == '\t') return drawText(sTab, x, y, fontName, fontSize, color, style);
    auto fontFace = getFontFace(fontName, fontSize, style);
    if (!fontFace) return x;

    const FontCharacter* ch = fontFace->getCharacter(c);
    if (!ch) return x;

    float l1 = lineHeight(fontName, fontSize, style);
    float startX = x;
    float currentX = x;
    float ll = underLineLength(fontSize), l2 = ll / 2;
    l2 = l2 >= 1 ? l2 : 1;
    float kl = fontSize >= 12 ? 3 * ll : ll;
    float hh = l1 - 1 - kl;
    float baselineY = y + hh;

    float xpos = x + ch->bearingX;
    float ypos = baselineY - ch->bearingY + l2;
    float w = (float)ch->width;
    float h = (float)ch->height;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);

    glColor4ub(color.r, color.g, color.b, color.a);
    glBindTexture(GL_TEXTURE_2D, ch->textureID);

    glBegin(GL_TRIANGLES);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos, ypos + h);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(xpos, ypos);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w, ypos);

    glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos, ypos + h);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w, ypos);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(xpos + w, ypos + h);
    glEnd();

    if (style & FontStyle::Bold)
    {
        for (int i = 1; i <= l2; i++)
        {
            glBegin(GL_TRIANGLES);
            glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos + i, ypos + h);
            glTexCoord2f(0.0f, 0.0f); glVertex2f(xpos + i, ypos);
            glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w + i, ypos);

            glTexCoord2f(0.0f, 1.0f); glVertex2f(xpos + i, ypos + h);
            glTexCoord2f(1.0f, 0.0f); glVertex2f(xpos + w + i, ypos);
            glTexCoord2f(1.0f, 1.0f); glVertex2f(xpos + w + i, ypos + h);
            glEnd();
        }
        currentX += l2;
    }
    currentX += (ch->advance >> 6);

    if (style & FontStyle::Underline)
    {
        float width = currentX - x;
        renderHorizontalLine(x, baselineY + kl, width, color, ll);
    }

    if (style & FontStyle::Strikeout)
    {
        float width = currentX - x;
        renderHorizontalLine(x, baselineY - hh / 4 - ll, width, color, ll);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    return currentX;
}

TextRenderer tr(&window);

#endif
