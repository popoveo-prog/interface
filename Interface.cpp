#ifndef Interface_cpp
#define Interface_cpp

#define NOMINMAX
#include <windows.h>
#include "Tools.hpp"
#include "Value.hpp"
#include "Scaner.hpp"
#include "glad.c"
#include "glad.h"
#include "glfw3.h"
#include "Clipboard.hpp"
#include <chrono>
#include <thread>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <psapi.h>
#include "resource.h"
#include <fstream>
#include "imagedata.cpp"

#pragma comment(linker, "/NODEFAULTLIB:MSVCRT")

RGBAColor Transp(0, 0, 0, 0);
RGBAColor White(255, 255, 255, 255);
RGBAColor Black(0, 0, 0, 255);
RGBAColor Green(0, 255, 0, 255);
RGBAColor Red(255, 0, 0, 255);
RGBAColor Blue(0, 0, 255, 255);
RGBAColor LightGray(230, 230, 230, 255);
RGBAColor Gray(128, 128, 128, 255);
RGBAColor DarkGray(80, 80, 80, 255);

enum class EventType
{
    None,
    KeyPressed,
    KeyReleased,
    CharInput,
    MouseMoved,
    MousePressed,
    MouseReleased,
    MouseScrolled,
    MouseDoubleClicked,  // НОВОЕ: событие двойного клика
    WindowResized
};

enum Anchors
{
    anNone = 0,
    anLeft = 1,
    anRight = 2,
    anTop = 4,
    anBottom = 8,
    anCenter = anLeft | anTop | anRight | anBottom,
    anLT = anLeft | anTop,
    anRB = anRight | anBottom,
    anRT = anRight | anTop,
    anLB = anLeft | anBottom,
    anLR = anLeft | anRight,
    anTB = anTop | anBottom,
};

enum Align
{
    alNone = 0,
    alLeft = 1,
    alTop = alLeft,
    alRight = 2,
    alBottom = alRight,
    alCenter = 3,
    alVert = alTop,
    alHoriz = alLeft,
    alMin = alLeft,
    alMax = alRight,
    alBorder = alCenter,
};

int anClient = anLeft | anRight | anTop | anBottom;

enum ImageAlign
{
    iaNone,
    iaLeftTop,
    iaRightTop,
    iaLeftBottom,
    iaRightBottom,
    iaLeftCenter,
    iaRightCenter,
    iaCenterTop,
    iaCenterBottom,
    iaCenter,
    iaScale,
    iaClient,
    iaMosaic,
};

enum BorderStyle
{
    bsNone = 0,
    bsConvex,
    bsConcave,
    bsFlat
};

static size_t getTotalVideoMemory(bool total)
{
    size_t maxVRAM;

    GLint totalMemory = 0;
    if (GLAD_GL_NVX_gpu_memory_info)
    {
        glGetIntegerv(total ? GL_GPU_MEMORY_INFO_DEDICATED_VIDMEM_NVX : GL_GPU_MEMORY_INFO_TOTAL_AVAILABLE_MEMORY_NVX, &totalMemory);
        maxVRAM = totalMemory * 1024ULL;
    }
    else
    {
        maxVRAM = (total ? 2ULL : 1ULL) * 1024 * 1024 * 1024;
    }
    return maxVRAM;
}

class View;
struct PointPositionResult
{
    PointPosition pointPosition = ppNone;
    View* object = nullptr;
};

struct Event
{
    EventType type = EventType::None;

    int key = 0;

    Uint32 character = 0;
    Uint32 terminator = 0;

    float mouseX = 0;
    float mouseY = 0;
    int mouseButton = 0;
    float scrollX = 0;
    float scrollY = 0;

    float windowWidth = 0;
    float windowHeight = 0;

    bool handled = false;
    Uint64 operTick = 0;
    PointPositionResult oper;
    RectF oldRect;
    Vector2F p;
    Vector2F dCA;
    Vector2F dCB;
    int operButton = 0;
    View* mouseObject = nullptr;
};

// ============================================================================
// АДАПТИВНЫЙ ТАЙМЕР - ПЕРЕПИСАН С НУЛЯ
// ============================================================================
class AdaptiveTimer
{
private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point _lastFrame;
    Clock::time_point _lastTick;
    Clock::time_point _lastCursorBlink;

    std::chrono::milliseconds _drawBudget;      // Бюджет времени на отрисовку
    std::chrono::milliseconds _tickInterval;    // Интервал вызова onTick()
    std::chrono::milliseconds _cursorBlinkInterval; // Интервал мигания курсора

    int _adaptiveStep = 2; // Шаг адаптации в миллисекундах
    bool _cursorVisible = true;

public:
    // Инициализация с целевыми частотами
    AdaptiveTimer(int targetFPS = 60, int tickHz = 60) :
        _drawBudget(1000 / targetFPS),           // Бюджет на отрисовку (16ms для 60 FPS)
        _tickInterval(1000 / tickHz),           // Интервал тиков (16ms для 60 Гц)
        _cursorBlinkInterval(500)               // Мигание курсора каждые 500ms
    {
        _lastFrame = Clock::now();
        _lastTick = _lastFrame;
        _lastCursorBlink = _lastFrame;
    }

    // Должны ли мы опрашивать события? ВСЕГДА ДА!
    bool shouldPollEvents() const { return true; }

    // Должны ли мы рисовать кадр?
    bool shouldDraw()
    {
        auto now = Clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - _lastFrame);
        return elapsed >= _drawBudget;
    }

    // Должны ли мы вызывать onTick()?
    bool shouldTick()
    {
        auto now = Clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - _lastTick);
        return elapsed >= _tickInterval;
    }

    // Нужно ли мигать курсором?
    bool shouldBlinkCursor()
    {
        auto now = Clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - _lastCursorBlink);
        if (elapsed >= _cursorBlinkInterval)
        {
            _lastCursorBlink = now;
            _cursorVisible = !_cursorVisible;
            return true;
        }
        return false;
    }

    // Виден ли курсор сейчас?
    bool isCursorVisible() const { return _cursorVisible; }

    // Обновляем время последнего кадра
    void frameDrawn(bool completedInTime)
    {
        _lastFrame = Clock::now();

        // Адаптируем бюджет времени на отрисовку
        if (completedInTime)
        {
            // Уменьшаем бюджет, если успеваем
            if (_drawBudget.count() > 1)
                _drawBudget -= std::chrono::milliseconds(_adaptiveStep);
        }
        else
        {
            // Увеличиваем бюджет, если не успеваем
            _drawBudget += std::chrono::milliseconds(_adaptiveStep * 2);
        }

        // Ограничиваем разумными пределами
        if (_drawBudget.count() < 1) _drawBudget = std::chrono::milliseconds(1);
        if (_drawBudget.count() > 33) _drawBudget = std::chrono::milliseconds(33); // ~30 FPS минимум
    }

    // Обновляем время последнего тика
    void tickProcessed()
    {
        _lastTick = Clock::now();
    }

    // Получить текущий бюджет времени
    std::chrono::milliseconds getDrawBudget() const { return _drawBudget; }

    // Получить время от последнего кадра
    std::chrono::milliseconds getTimeSinceLastFrame() const
    {
        auto now = Clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(now - _lastFrame);
    }
};

// ============================================================================
// GLWindow - ОСНОВНОЕ ОКНО
// ============================================================================
BEGIN(GLWindowPS, public Linked)
protected:
    PROP(Vector2F, pos);
    PROP(Vector2F, size);
public:
    virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override
    {
        saveVector2F(buffer, tab, "pos", _pos);
        saveVector2F(buffer, tab, "size", _size);
    }
    virtual bool loadFields(JSONData* data, LS2Array* classes) override
    {
        if (!loadVector2F(_pos, data, "pos")) return false;
        if (!loadVector2F(_size, data, "size")) return false;
        return true;
    }
END(GLWindowPS)

class GLWindow
{
protected:
    struct KeyboardEvent
    {
        enum Type { KeyPress, KeyRelease, KeyRepeat };
        Type type;
        int key;
        int scancode;
        int mods;
    };

    struct CharEvent
    {
        uint32_t codepoint;
    };

    std::vector<KeyboardEvent> _keyboardEvents;
    std::vector<CharEvent> _charEvents;

    GLFWwindow* _window;
    float _width;
    float _height;
    ustring _title;

    Event _event;

    bool _hasScroll = false;

    bool _mouseButtons[GLFW_MOUSE_BUTTON_LAST + 1] = {};
    bool _keyStates[GLFW_KEY_LAST + 1] = {};

    float _lastMouseX = 0;
    float _lastMouseY = 0;
    float _scrollX = 0;
    float _scrollY = 0;
    float _oldWidth = 0;
    float _oldHeight = 0;

    GLuint _colorKeyShaderProgram = 0;
    GLint _colorKeyUniform = 0;
    GLint _thresholdUniform = 0;

    std::unordered_map<int, GLFWcursor*> _cursors;

    View* _main;

    PROPD(View*, active, nullptr)
    PROPD(Uint32, tick, 0);
    PROPD(bool, inAlign, false);
    PROPD(View*, prevActive, nullptr)

    RectF _scissorClip;
    bool _isService = false;

    AdaptiveTimer _timer;
    std::chrono::steady_clock::time_point _appStartTime;

    // НОВОЕ: переменные для отслеживания двойного клика
    std::chrono::steady_clock::time_point _lastClickTime;
    float _lastClickX = 0;
    float _lastClickY = 0;
    int _clickCount = 0;
    static constexpr std::chrono::milliseconds DOUBLE_CLICK_INTERVAL = std::chrono::milliseconds(500); // 500 мс для двойного клика
    static constexpr float DOUBLE_CLICK_DISTANCE = 5.0f; // Максимальное расстояние между кликами в пикселях

public:
    GLWindow(const ustring& name = "", float width = 800, float height = 600) :
        _title(name), _width(width), _height(height),
        _timer(60, 60), _appStartTime(std::chrono::steady_clock::now()),
        _lastClickTime(std::chrono::steady_clock::now())
    {
        initialize();
        mainInit();
    }
    ~GLWindow()
    {
        tagFree(_main);
        for (auto& pair : _cursors) glfwDestroyCursor(pair.second);
        glfwDestroyWindow(_window);
        glfwTerminate();
        glDeleteProgram(_colorKeyShaderProgram);
    }

    // Время работы приложения в миллисекундах
    std::chrono::milliseconds getAppTime() const
    {
        auto now = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(now - _appStartTime);
    }

    // Виден ли курсор сейчас? (для мигания)
    bool isCursorVisible() const { return _timer.isCursorVisible(); }

    // Нужно ли мигать курсором?
    bool shouldBlinkCursor() { return _timer.shouldBlinkCursor(); }

    bool mouseButtons(int num) { return _mouseButtons[num]; }
    bool keyStates(int num) { return _keyStates[num]; }

    void clearEventValues()
    {
        for (int i = 0; i <= GLFW_MOUSE_BUTTON_LAST; i++) _mouseButtons[i] = false;
        for (int i = 0; i <= GLFW_KEY_LAST; i++) _keyStates[i] = false;
        scissorClip(ERectF);
        _keyboardEvents.clear();
        _charEvents.clear();
        _event = Event();
        _lastMouseX = 0,
            _lastMouseY = 0;
        _scrollX = 0,
            _scrollY = 0;
        _hasScroll = false;
        _keyboardEvents.clear();
        _charEvents.clear();
        _oldWidth = 0,
            _oldHeight = 0;
        _isService = false;
        _inAlign = false;
        _tick = 0;
        _active = nullptr;
        _prevActive = nullptr;
        // НЕ сбрасываем _clickCount здесь, чтобы сохранить состояние между событиями
    }

    View* main() const { return _main; }
    void main(Linked* main) { tagSet(&_main, main); }
    void cursor(PointPosition pp);
    bool shouldClose() const { return glfwWindowShouldClose(_window); }
    void swapBuffers() { glfwSwapBuffers(_window); }
    void pollEvents() { glfwPollEvents(); }
    bool mouseChange();
    bool control() { return _keyStates[GLFW_KEY_LEFT_CONTROL] || _keyStates[GLFW_KEY_RIGHT_CONTROL]; }
    bool shift() { return _keyStates[GLFW_KEY_LEFT_SHIFT] || _keyStates[GLFW_KEY_RIGHT_SHIFT]; }
    bool alt() { return _keyStates[GLFW_KEY_LEFT_ALT] || _keyStates[GLFW_KEY_RIGHT_ALT]; }

    // Вызов onTick() для всех View с фиксированной частотой
    void processTicks()
    {
        if (_timer.shouldTick())
        {
            onTick(_main);
            _timer.tickProcessed();
        }
    }

    Vector2F pos()
    {
        int x, y;
        glfwGetWindowPos(_window, &x, &y);
        return Vector2F((float)x, (float)y);
    }
    void pos(const Vector2F& p)
    {
        int x = (int)p.x, y = (int)p.y;
        glfwSetWindowPos(_window, x, y);
    }
    Vector2F size() { return Vector2F((float)_width, (float)_height); }
    void size(const Vector2F& s)
    {
        if (s.x != _width || s.y != _height)
        {
            _width = s.x;
            _height = s.y;
            glfwSetWindowSize(_window, (GLsizei)_width, (GLsizei)_height);
        }
    }

    void clear(float r = 0.0f, float g = 0.0f, float b = 0.0f, float a = 1.0f)
    {
        glClearColor(r, g, b, a);
        glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    }

    void clear(RGBAColor c) { clear((float)c.r / 255.0f, (float)c.g / 255.0f, (float)c.b / 255.0f, (float)c.a / 255.0f); }

    GLFWwindow* window() const { return _window; }
    float width() const { return _width; }
    float height() const { return _height; }
    ustring title() const { return _title; }
    void title(const ustring& title)
    {
        if (_title != title)
        {
            _title = title;
            glfwSetWindowTitle(_window, _title.utf8().c_str());
        }
    }
    void width(float width)
    {
        if (_width != width)
        {
            _oldWidth = _width;
            _width = width;
            glfwSetWindowSize(_window, (GLsizei)_width, (GLsizei)_height);
        }
    }
    void height(float height)
    {
        if (_height != height)
        {
            _oldHeight = _height;
            _height = height;
            glfwSetWindowSize(_window, (GLsizei)_width, (GLsizei)_height);
        }
    }
    RectF rect() const { return RectF(0, 0, _width - 1, _height - 1); }
    GLuint colorKeyShaderProgram() const { return _colorKeyShaderProgram; }
    GLint colorKeyUniform() const { return _colorKeyUniform; }
    GLint thresholdUniform() const { return _thresholdUniform; }

    void draw();
    void drawRect(float x0, float y0, float x1, float y1, const RGBAColor& color)
    {
        const float eps = 1.01f;
        glColor4ub(color.r, color.g, color.b, color.a);
        glBegin(GL_QUADS);
        glVertex2f(x0, y0);
        glVertex2f(x1 + eps, y0);
        glVertex2f(x1 + eps, y1 + eps);
        glVertex2f(x0, y1 + eps);
        glEnd();
    }
    void drawLine(float x1, float y1, float x2, float y2, const RGBAColor& color)
    {
        const float pixelOffset = 0.5f; // или 0.375f для старых драйверов

        glColor4ub(color.r, color.g, color.b, color.a);
        glLineWidth(1.0f);
        glBegin(GL_LINES);
        glVertex2f(x1 + pixelOffset, y1 + pixelOffset);
        glVertex2f(x2 + pixelOffset, y2 + pixelOffset);
        glEnd();
    }
    void drawLineInvert(float x1, float y1, float x2, float y2)
    {
        const float pixelOffset = 0.5f; // или 0.375f для старых драйверов

        glEnable(GL_COLOR_LOGIC_OP);
        glLogicOp(GL_INVERT);
        glColor3f(1.0f, 1.0f, 1.0f);

        glLineWidth(1.0f);
        glBegin(GL_LINES);
        glVertex2f(x1 + pixelOffset, y1 + pixelOffset);
        glVertex2f(x2 + pixelOffset, y2 + pixelOffset);
        glEnd();

        glDisable(GL_COLOR_LOGIC_OP);
    }
    void drawRect(const RectF& rect, const RGBAColor& color) { drawRect(rect.x0, rect.y0, rect.x1, rect.y1, color); }
    void drawLine(Vector2F a, Vector2F b, const RGBAColor& color) { drawLine(a.x, a.y, b.x, b.y, color); }
    void drawRectGrad(const RectF& rect, const RGBAColor colors[4])
    {
        const float eps = 1.01f;
        glBegin(GL_QUADS);
        glColor4ub(colors[0].r, colors[0].g, colors[0].b, colors[0].a);
        glVertex2f(rect.x0, rect.y0);
        glColor4ub(colors[1].r, colors[1].g, colors[1].b, colors[1].a);
        glVertex2f(rect.x1 + eps, rect.y0);
        glColor4ub(colors[2].r, colors[2].g, colors[2].b, colors[2].a);
        glVertex2f(rect.x1 + eps, rect.y1 + eps);
        glColor4ub(colors[3].r, colors[3].g, colors[3].b, colors[3].a);
        glVertex2f(rect.x0, rect.y1 + eps);
        glEnd();
    }
    void drawInvertRect(float x0, float y0, float x1, float y1)
    {
        const float eps = 1.01f;
        glEnable(GL_COLOR_LOGIC_OP);
        glLogicOp(GL_INVERT);
        glBegin(GL_QUADS);
        glVertex2f(x0, y0);
        glVertex2f(x1 + eps, y0);
        glVertex2f(x1 + eps, y1 + eps);
        glVertex2f(x0, y1 + eps);
        glEnd();
        glDisable(GL_COLOR_LOGIC_OP);
    }
    void drawInvertRect(const RectF& rect) { drawInvertRect(rect.x0, rect.y0, rect.x1, rect.y1); }

    void setScissor(const RectF& clip)
    {
        if (!clip)
        {
            disableScissor();
            return;
        }
        glEnable(GL_SCISSOR_TEST);
        GLint x = static_cast<GLint>(clip.x0);
        GLint y = static_cast<GLint>(_height - clip.y1 - 1);
        GLsizei width = static_cast<GLsizei>(clip.x1 - clip.x0 + 1);
        GLsizei height = static_cast<GLsizei>(clip.y1 - clip.y0 + 1);
        if (width < 0) width = 0;
        if (height < 0) height = 0;
        glScissor(x, y, width, height);
        _scissorClip = clip;
    }
    void disableScissor()
    {
        glDisable(GL_SCISSOR_TEST);
        _scissorClip = ERectF;
    }
    RectF scissorClip() { return _scissorClip; }
    void scissorClip(const RectF& scissorClip) { setScissor(scissorClip); }
    bool isService() { return _isService; }
    void isService(bool isService)
    {
        _isService = isService;
    }

    Event& event() { return _event; }
    bool pollEvent();                 // Обработать одно событие
    bool translateEvent();            // Преобразовать GLFW события в наши
    void processAllEvents();          // Обработать все накопленные события

    void saveParameters(const ustring& path)
    {
        Collection params;
        GLWindowPS* ps = new GLWindowPS;
        params.name(new ustring("OpenGL window parameters"));
        ps->pos(pos());
        ps->size(size());
        params.add(ps);
        params.add((Linked*)_main);
        saveClassToFile<Collection>(path, params);
    }
    void loadParameters(const ustring& path)
    {
        Collection params;
        loadClassFromFile<Collection>(params, path);
        GLWindowPS* ps = (GLWindowPS*)params.at(0);
        pos(ps->pos());
        size(ps->size());
        tagSet(&_main, params.at(1));
        clearEventValues();
    }

    AdaptiveTimer& timer() { return _timer; }

protected:
    void mainInit();
    void setupEventCallbacks();
    void initialize();
    void handleResize(float width, float height);
    void onTick(View* v = nullptr);   // Вызов onTick() для View
};

GLWindow window("OpenGL Test");

void GLWindow::initialize()
{
    glfwWindowHint(GLFW_STICKY_KEYS, GLFW_TRUE);

    _oldWidth = _width;
    _oldHeight = _height;

    glfwSetErrorCallback([](int error, const char* description) { MessageBoxA(NULL, description, "GLFW Error", MB_ICONERROR | MB_OK); });

    if (!glfwInit()) throw std::runtime_error("Failed to initialize GLFW");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    _window = glfwCreateWindow((GLsizei)_width, (GLsizei)_height, _title.utf8().c_str(), NULL, NULL);
    if (!_window)
    {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(_window);
    glfwSetWindowUserPointer(_window, this);
    glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int width, int height)
        {
            GLWindow* self = static_cast<GLWindow*>(glfwGetWindowUserPointer(window));
            if (self) self->handleResize((float)width, (float)height);
        });
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) throw std::runtime_error("Failed to initialize GLAD");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);

    glViewport(0, 0, (GLsizei)_width, (GLsizei)_height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, (GLsizei)_width, (GLsizei)_height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    setupEventCallbacks();

    const char* vertexShaderSource =
        "void main() {\n"
        "    gl_TexCoord[0] = gl_MultiTexCoord0;\n"
        "    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;\n"
        "    gl_FrontColor = gl_Color;\n"
        "}\n";

    const char* fragmentShaderSource =
        "uniform sampler2D texture;\n"
        "uniform vec3 colorKey;\n"
        "uniform float threshold;\n"
        "\n"
        "void main() {\n"
        "    vec4 color = texture2D(texture, gl_TexCoord[0].st);\n"
        "    vec3 diff = abs(color.rgb - colorKey);\n"
        "    if (diff.r <= threshold && diff.g <= threshold && diff.b <= threshold) {\n"
        "        discard;\n"
        "    }\n"
        "    gl_FragColor = color * gl_Color;\n"
        "}\n";

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    _colorKeyShaderProgram = glCreateProgram();
    glAttachShader(_colorKeyShaderProgram, vertexShader);
    glAttachShader(_colorKeyShaderProgram, fragmentShader);
    glLinkProgram(_colorKeyShaderProgram);

    _colorKeyUniform = glGetUniformLocation(_colorKeyShaderProgram, "colorKey");
    _thresholdUniform = glGetUniformLocation(_colorKeyShaderProgram, "threshold");

    GLint success;
    glGetProgramiv(_colorKeyShaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetProgramInfoLog(_colorKeyShaderProgram, 512, NULL, infoLog);
        throw std::runtime_error(string("Failed to create GLFW window: ") + infoLog);
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    _cursors[GLFW_ARROW_CURSOR] = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
    _cursors[GLFW_HRESIZE_CURSOR] = glfwCreateStandardCursor(GLFW_HRESIZE_CURSOR);
    _cursors[GLFW_VRESIZE_CURSOR] = glfwCreateStandardCursor(GLFW_VRESIZE_CURSOR);
    _cursors[GLFW_RESIZE_NWSE_CURSOR] = glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR);
    _cursors[GLFW_RESIZE_NESW_CURSOR] = glfwCreateStandardCursor(GLFW_RESIZE_NESW_CURSOR);
    _cursors[GLFW_HAND_CURSOR] = glfwCreateStandardCursor(GLFW_HAND_CURSOR);
}

void GLWindow::cursor(PointPosition pp)
{
    int cursorType = GLFW_ARROW_CURSOR;

    switch (pp)
    {
    case ppLeft:
    case ppRight:
        cursorType = GLFW_HRESIZE_CURSOR;
        break;
    case ppTop:
    case ppBottom:
        cursorType = GLFW_VRESIZE_CURSOR;
        break;
    case ppLeftTop:
    case ppRightBottom:
        cursorType = GLFW_RESIZE_NWSE_CURSOR;
        break;
    case ppRightTop:
    case ppLeftBottom:
        cursorType = GLFW_RESIZE_NESW_CURSOR;
        break;
    case ppMove:
        cursorType = GLFW_HAND_CURSOR;
        break;
    }

    if (_cursors.find(cursorType) != _cursors.end())
        glfwSetCursor(_window, _cursors[cursorType]);
}

void GLWindow::setupEventCallbacks()
{
    glfwSetKeyCallback(_window, [](GLFWwindow* window, int key, int scancode, int action, int mods)
        {
            GLWindow* self = static_cast<GLWindow*>(glfwGetWindowUserPointer(window));
            if (!self) return;

            KeyboardEvent event;
            event.key = key;
            event.scancode = scancode;
            event.mods = mods;

            switch (action)
            {
            case GLFW_PRESS:
                event.type = KeyboardEvent::KeyPress;
                self->_keyboardEvents.push_back(event);
                break;
            case GLFW_RELEASE:
                event.type = KeyboardEvent::KeyRelease;
                self->_keyboardEvents.push_back(event);
                break;
            case GLFW_REPEAT:
                event.type = KeyboardEvent::KeyRepeat;
                self->_keyboardEvents.push_back(event);
                break;
            }
        });

    glfwSetCharCallback(_window, [](GLFWwindow* window, unsigned int codepoint)
        {
            GLWindow* self = static_cast<GLWindow*>(glfwGetWindowUserPointer(window));
            if (self)
            {
                CharEvent event;
                event.codepoint = codepoint;
                self->_charEvents.push_back(event);
            }
        });

    glfwSetScrollCallback(_window, [](GLFWwindow* window, double xoffset, double yoffset)
        {
            GLWindow* self = static_cast<GLWindow*>(glfwGetWindowUserPointer(window));
            if (self)
            {
                self->_scrollX = static_cast<float>(xoffset);
                self->_scrollY = static_cast<float>(yoffset);
                self->_hasScroll = true;
            }
        });
}

bool GLWindow::translateEvent()
{
    _tick++;

    if (!_charEvents.empty())
    {
        CharEvent ce = _charEvents.front();
        _charEvents.erase(_charEvents.begin());

        _event.type = EventType::CharInput;
        _event.character = ce.codepoint;
        return true;
    }

    if (!_keyboardEvents.empty())
    {
        KeyboardEvent ke = _keyboardEvents.front();
        _keyboardEvents.erase(_keyboardEvents.begin());

        bool currentState = (ke.type == KeyboardEvent::KeyPress || ke.type == KeyboardEvent::KeyRepeat);
        _keyStates[ke.key] = currentState;

        if (ke.type == KeyboardEvent::KeyPress || ke.type == KeyboardEvent::KeyRepeat)
        {
            _event.type = EventType::KeyPressed;
            _event.key = ke.key;
        }
        else
        {
            _event.type = EventType::KeyReleased;
            _event.key = ke.key;
        }
        return true;
    }

    if (_width != _oldWidth || _height != _oldHeight)
    {
        _event.type = EventType::WindowResized;
        _event.windowWidth = _width;
        _event.windowHeight = _height;
        _oldWidth = _width;
        _oldHeight = _height;
        return true;
    }

    double mouseX, mouseY;
    glfwGetCursorPos(_window, &mouseX, &mouseY);
    float floatMouseX = static_cast<float>(mouseX);
    float floatMouseY = static_cast<float>(mouseY);

    if (floatMouseX != _lastMouseX || floatMouseY != _lastMouseY)
    {
        _event.type = EventType::MouseMoved;
        _event.mouseX = floatMouseX;
        _event.mouseY = floatMouseY;
        _lastMouseX = floatMouseX;
        _lastMouseY = floatMouseY;
        return true;
    }

    for (int button = 0; button <= GLFW_MOUSE_BUTTON_LAST; button++)
    {
        int state = glfwGetMouseButton(_window, button);
        bool currentState = (state == GLFW_PRESS);

        if (currentState != _mouseButtons[button])
        {
            auto now = std::chrono::steady_clock::now();

            if (currentState && button == GLFW_MOUSE_BUTTON_LEFT) // Левая кнопка нажата
            {
                // Проверяем, является ли это двойным кликом
                auto timeSinceLastClick = std::chrono::duration_cast<std::chrono::milliseconds>(now - _lastClickTime);
                float distance = sqrtf(
                    (floatMouseX - _lastClickX) * (floatMouseX - _lastClickX) +
                    (floatMouseY - _lastClickY) * (floatMouseY - _lastClickY)
                );

                if (timeSinceLastClick <= DOUBLE_CLICK_INTERVAL &&
                    distance <= DOUBLE_CLICK_DISTANCE &&
                    _clickCount < 2)
                {
                    _clickCount++;
                    if (_clickCount == 2) // Второй клик в серии - это двойной клик
                    {
                        _event.type = EventType::MouseDoubleClicked;
                        _event.mouseButton = button;
                        _event.mouseX = floatMouseX;
                        _event.mouseY = floatMouseY;
                        _mouseButtons[button] = currentState;

                        // Сбрасываем счетчик после обработки двойного клика
                        _clickCount = 0;
                        return true;
                    }
                }
                else
                {
                    // Слишком долго или далеко - начинаем новый отсчет
                    _clickCount = 1;
                }

                // Сохраняем время и координаты клика
                _lastClickTime = now;
                _lastClickX = floatMouseX;
                _lastClickY = floatMouseY;

                // Также генерируем обычное событие нажатия
                _event.type = EventType::MousePressed;
                _event.mouseButton = button;
                _event.mouseX = floatMouseX;
                _event.mouseY = floatMouseY;
                _mouseButtons[button] = currentState;
                return true;
            }
            else if (!currentState && button == GLFW_MOUSE_BUTTON_LEFT) // Левая кнопка отпущена
            {
                // Генерируем обычное событие отпускания
                _event.type = EventType::MouseReleased;
                _event.mouseButton = button;
                _event.mouseX = floatMouseX;
                _event.mouseY = floatMouseY;
                _mouseButtons[button] = currentState;
                return true;
            }
            else // Другие кнопки мыши
            {
                if (currentState)
                {
                    _event.type = EventType::MousePressed;
                }
                else
                {
                    _event.type = EventType::MouseReleased;
                }
                _event.mouseButton = button;
                _event.mouseX = floatMouseX;
                _event.mouseY = floatMouseY;
                _mouseButtons[button] = currentState;
                return true;
            }
        }
    }

    if (_hasScroll)
    {
        _event.type = EventType::MouseScrolled;
        _event.scrollX = _scrollX;
        _event.scrollY = _scrollY;
        _hasScroll = false;
        _scrollX = _scrollY = 0;
        return true;
    }

    // Сброс счетчика кликов, если прошло слишком много времени
    auto now = std::chrono::steady_clock::now();
    auto timeSinceLastClick = std::chrono::duration_cast<std::chrono::milliseconds>(now - _lastClickTime);
    if (timeSinceLastClick > DOUBLE_CLICK_INTERVAL && _clickCount > 0)
    {
        _clickCount = 0;
    }

    return false;
}

// Обработать ВСЕ накопленные события
void GLWindow::processAllEvents()
{
    while (pollEvent())
    {
        // События обрабатываются внутри pollEvent()
    }
}

#include "Text.cpp"

Vector2F minView(15, 15);
Vector2F VF5(5.0f, 5.0f);
float DC = 10;
float DCBorder = 5;
//ustring fontPath = rootPath + "Res\\UbuntuMono-Regular.ttf";
ustring fontPath = rootPath + "Res\\DejaVuSansMono.ttf";
ustring defFontName(fontPath.utf8().c_str(), true);
int defFontStyle = FontStyle::Normal;
int defFontSize = 12;
RGBAColor defFontColor(Black);

RGBAColor defActiveGroundColor(200, 230, 255, 150);
RGBAColor defDisableGroundColor(200, 200, 200, 255);
RGBAColor defEOLnColor(200, 255, 200, 255);
RGBAColor defCommentColor(200, 200, 100, 255);
RGBAColor defStringColor(0, 100, 0, 255);
RGBAColor defNumberColor(100, 100, 200, 255);
RGBAColor defIdentColor(0, 0, 0, 255);
RGBAColor defRusIdentColor(0, 0, 100, 255);
RGBAColor defOperColor(200, 100, 100, 255);
RGBAColor defUnknownColor(200, 100, 200, 255);

RectF oneRect(1.0f, 1.0f, 1.0f, 1.0f);

#define VIEW Array<View*, true, true, true, true, true, true>

using EventPtr = void(*)(View*);
#define IFEVENT(EventName) if (!EventName##Event()) EventName##Internal(); else { EventName##Event()(this); if (!event().handled) EventName##Internal(); }

BEGIN2(View, public VIEW, public DataValue)
protected:
    RectF _rect;
    RGBAColor _backgroundGradient[4] = { LightGray, LightGray, Gray, Gray };
    Vector2F _parall;
    BitArray _flags;
    BorderStyle _borderStyle = bsConcave;
    Align _vAlign = alTop;
    Align _hAlign = alLeft;

public:
    //1  container
    //2  alignHoriz
    //3  alignClient
    //4  alignMin
    //5  cellMode
    //6  alignProp
    //7  table
    //8  disableAlign
    //9  editView
    //10 alignUnvisible
    //11 inEdit
    //12 alignBorder
    FPROP(visible, 20)
    FPROP(enabled, 21)
    FPROP(disableCurParX, 22)
    FPROP(disableCurParY, 23)
    FPROP(disableParallX, 24)
    FPROP(disableParallY, 25)
    FPROP(withoutBackground, 26)
    FPROP(showShadow, 27)
    FPROP(showGradient, 28)
    FPROP(disableResizeL, 29)
    FPROP(disableResizeR, 30)
    FPROP(disableResizeT, 31)
    FPROP(disableResizeB, 32)
    FPROP(disableServiceL, 33)
    FPROP(disableServiceR, 34)
    FPROP(disableServiceT, 35)
    FPROP(disableServiceB, 36)
    FPROP(disableGroup, 37)
    FPROP(service, 38)
    FPROP(disableMove, 39)
    FPROP(disableSelect, 40)
    FPROP(disableCorrectView, 41)
    FPROP(disableCursor, 42)
    FPROP(insertMode, 43)
    FPROP(multiLine, 44)
    FPROP(squareSel, 45)
    FPROP(readOnly, 46)
    FPROP(canChangeComposition, 47)
    FPROP(highlighting, 48)
    FPROP(showActiveGround, 49)
    FPROP(showDisableGround, 50)
    FPROP(alignRB, 51)
    FPROP(drawBack, 52)
    FPROP(disableFocus, 53)
    FPROP(disableHProp, 54)
    FPROP(disableVProp, 55)
    FPROP(disableEOLn, 56)
    FPROP(disableHActiveLines, 57)
    FPROP(disableVActiveLines, 58)
    FPROP(limitHActiveLines, 59)
    FPROP(limitVActiveLines, 60)
    FPROP(topWindow, 61)
    FPROP(tempWindow, 62)
    FPROP(activeCircle, 63)

    PROPD(RectF, margin, oneRect)
    VPROPLD(ImageData*, image, nullptr)
    PROPD(unsigned char, alpha, 255)
    PROPD(RGBAColor, colorKey, 0)
    PROPD(float, threshold, 0.1F)
    PROPD(ImageAlign, imageAlign, iaNone)
    PROPD(Uint32, anchors, anLeft | anTop)
    PROPD(float, interval, 0.0f)
    PROPD(RGBAColor, color, White)
    PROPD(RGBAColor, lightBorderColor, LightGray)
    PROPD(RGBAColor, darkBorderColor, Gray)
    PROPD(float, shadowIntensity, 0.3F)
    PROPD(Vector2F, shadowOffset, VF5)
    PROP(Vector2I, selStart)
    PROP(Vector2I, selEnd)
    PROPLD(ustring*, fontName, &defFontName)
    PROPD(int, fontStyle, defFontStyle)
    PROPD(int, fontSize, defFontSize)
    PROPD(RGBAColor, fontColor, defFontColor)

    PROPD(RGBAColor, activeGroundColor, defActiveGroundColor)
    PROPD(RGBAColor, disableGroundColor, defDisableGroundColor)
    PROPD(RGBAColor, EOLnColor, defEOLnColor)
    PROPD(RGBAColor, commentColor, defCommentColor)
    PROPD(RGBAColor, stringColor, defStringColor)
    PROPD(RGBAColor, numberColor, defNumberColor)
    PROPD(RGBAColor, identColor, defIdentColor)
    PROPD(RGBAColor, rusIdentColor, defRusIdentColor)
    PROPD(RGBAColor, operColor, defOperColor)
    PROPD(RGBAColor, unknownColor, defUnknownColor)
    VPROPLD(View*, item, nullptr);
    VPROPLD(View*, context, nullptr);

    PROPD(EventPtr, onTickEvent, nullptr);
    PROPD(EventPtr, onChangeEvent, nullptr);
    PROPD(EventPtr, onOperBeginEvent, nullptr);
    PROPD(EventPtr, onOperEndEvent, nullptr);
    PROPD(EventPtr, onMouseEnterEvent, nullptr);
    PROPD(EventPtr, onMouseLeaveEvent, nullptr);
    PROPD(EventPtr, onMouseMoveEvent, nullptr);
    PROPD(EventPtr, onMouseRightPressedEvent, nullptr);
    PROPD(EventPtr, onMouseMiddlePressedEvent, nullptr);
    PROPD(EventPtr, onMouseLeftReleasedEvent, nullptr);
    PROPD(EventPtr, onMouseRightReleasedEvent, nullptr);
    PROPD(EventPtr, onMouseMiddleReleasedEvent, nullptr);
    PROPD(EventPtr, onMouseDoubleClickEvent, nullptr);
    PROPD(EventPtr, onKeyReleasedEvent, nullptr);
    PROPD(EventPtr, onServiceEvent, nullptr);
    PROPD(EventPtr, onEnterEvent, nullptr);
    PROPD(EventPtr, onLeaveEvent, nullptr);
    PROPD(EventPtr, onOperProcessEvent, nullptr);
    PROPD(EventPtr, onOperTickEvent, nullptr);
    PROPD(EventPtr, onMouseLeftPressedEvent, nullptr);
    PROPD(EventPtr, onMouseScrollEvent, nullptr);
    PROPD(EventPtr, onCharInputEvent, nullptr);
    PROPD(EventPtr, onKeyPressedEvent, nullptr);

public:
    void init()
    {
        _compare = (Compare*)&CompareByPtr;
        visible(true);
        enabled(true);
        alignClient(true);
        disableServiceLT(true);
        disableGroup(true);
        alignBorder(true);
        insertMode(true);
        inEdit(true);
        canChangeComposition(true);
        showActiveGround(false);
        disableActiveLines(true);
        disableCorrectView(true);
    }
    View(const RectF& rect = ERectF, const RGBAColor& color = White, BorderStyle border = bsConcave) : _rect(rect), _color(color), _borderStyle(border) { init(); }
    View(float x0, float y0, float x1, float y1, const RGBAColor& color = White, BorderStyle border = bsConcave) : _rect(x0, y0, x1, y1), _color(color), _borderStyle(border) { init(); }
    virtual ~View() { tagFree(_fontName); tagFree(&_image); }

    bool inAlign();
    void inAlign(bool inAlign);
    Align vAlign() { return _vAlign; }
    Align hAlign() { return _hAlign; }
    void vAlign(Align vAlign)
    {
        _vAlign = vAlign;
        if (editView()) scrollTo();
    }
    void hAlign(Align hAlign)
    {
        _hAlign = hAlign;
        if (editView()) scrollTo();
    }
    bool container() const { return _flags.get(1); }
    bool alignHoriz() const { return _flags.get(2); }
    bool alignClient() const { return _flags.get(3); }
    bool alignMin() const { return _flags.get(4); }
    bool cellMode() const { return _flags.get(5); }
    bool alignProp() const { return _flags.get(6); }
    bool table() const { return _flags.get(7); }
    bool disableAlign() const { return _flags.get(8); }
    bool editView() const { return _flags.get(9); }
    bool alignUnvisible() const { return _flags.get(10); }
    bool inEdit() { return _flags.get(11); }
    bool alignBorder() const { return _flags.get(12); }
    void container(bool container)
    {
        _flags.set(1, container);
        align();
    }
    void alignHoriz(bool alignHoriz)
    {
        _flags.set(2, alignHoriz);
        align();
    }
    void alignClient(bool alignClient)
    {
        _flags.set(3, alignClient);
        align();
    }
    void alignMin(bool alignMin)
    {
        _flags.set(4, alignMin);
        align();
    }
    void cellMode(bool cellMode)
    {
        _flags.set(5, cellMode);
        if (cellMode) inEdit(false); else inEdit(true);
    }
    void alignProp(bool alignProp)
    {
        _flags.set(6, alignProp);
        align();
    }
    void disableAlign(bool disableAlign)
    {
        _flags.set(8, disableAlign);
        align();
    }
    void editView(bool editView)
    {
        _flags.set(9, editView);
        if (editView) scrollTo();
    }
    void alignUnvisible(bool alignUnvisible)
    {
        _flags.set(10, alignUnvisible);
        if (alignUnvisible) align();
    }
    void inEdit(bool inEdit)
    {
        _flags.set(11, inEdit);
        //disableCursor(!inEdit);
    }
    void alignBorder(bool alignBorder)
    {
        _flags.set(12, alignBorder);
        align();
    }
    void alignContainer(Align alContainer, Align alBorder, bool alProp = false)
    {
        _flags.set(1, alContainer);
        _flags.set(2, alContainer == alHoriz);
        switch (alBorder)
        {
            case alNone:
                _flags.set(3, false);
                _flags.set(4, false);
                _flags.set(12, false);
                break;
            case alMin:
                _flags.set(3, false);
                _flags.set(4, true);
                _flags.set(12, true);
                break;
            case alCenter:
                _flags.set(3, true);
                _flags.set(4, false);
                _flags.set(12, true);
                break;
            case alMax:
            default:
                _flags.set(3, false);
                _flags.set(4, false);
                _flags.set(12, true);
                break;
        }
        _flags.set(6, alProp);
        if (alContainer && (alBorder || alProp)) align();
    }
    void table(bool table, DataTag* value);
    BorderStyle borderStyle() { return _borderStyle; }
    void borderStyle(BorderStyle borderStyle) { _borderStyle = borderStyle; }

    Vector2F minSize() const { return minView; }
    Vector2F parall() const { return _parall; }
    Vector2F curPar() const
    {
        View* r = root();
        if (!r) return Vector2F();
        Vector2F p = r->parall();
        return Vector2F(disableCurParX() ? 0 : p.x, disableCurParY() ? 0 : p.y);
    }
    void parall(const Vector2F& v)
    {
        bool needSync = false;
        if (!disableParallX()) { _parall.x = v.x; needSync = true; }
        if (!disableParallY()) { _parall.y = v.y; needSync = true; }
        if (needSync)
        {
            View* r = root();
            if (r && r->table()) r->parallTableSync(index());
        }
    }
    void parallX(float v)
    {
        if (!disableParallX())
        {
            _parall.x = v;
            View* r = root();
            if (r && r->table()) r->parallTableSync(index());
        }
    }
    void parallY(float v)
    {
        if (!disableParallY())
        {
            _parall.y = v;
            View* r = root();
            if (r && r->table()) r->parallTableSync(index());
        }
    }
    float parallX() const { return _parall.x; }
    float parallY() const { return _parall.y; }
    Vector2F offs() const
    {
        View* r = (View*)root(), * x = (View*)this;
        Vector2F res;
        while (r) { res += r->rect().a + x->curPar(); x = r; r = r->root(); }
        return res;
    }
    virtual void rect(const RectF& rect)
    {
        RectF oldRect = this->rect();
        RectF newRect = rect;
        Vector2F minSize = this->minSize();
        if (newRect.w() < minSize.x) newRect.w(minSize.x);
        if (newRect.h() < minSize.y) newRect.h(minSize.y);
        _rect = newRect;
        setAnchors(oldRect);
        align();
        if (!inAlign() && this->rect().isResize(oldRect))
        {
            inAlign(true);
            View* r = root();
            if (r)
            {
                View* r2 = r->root();
                if (r2 && r2->table()) r2->alignTableSync(r->index(), index());
            }
            inAlign(false);
        }
    }
    virtual RectF rect() const { return _rect; }
    View* root2() { return root() ? root()->root() : nullptr; }
    virtual RectF client() const { return rect().inSet(margin()); }
    virtual void client(RectF client) { rect(client.inSet(-margin())); }
    void rect(float x0, float y0, float x1, float y1) { rect(RectF(x0, y0, x1, y1)); }
    void rect(Vector2F a, Vector2F b) { rect(RectF(a, b)); }
    void moveRect(Vector2F p)
    {
        Vector2F dxy = rect().dxy();
        rect(p, p + dxy);
    }
    virtual float serviceSize() { return DC; }
    virtual RectF leftServiceRect(float dC = DC)
    {
        RectF r = client();
        RectF res = RectF(r.x0, r.y0, r.x0 + dC - 1, r.y1);
        return res -= rect().a;
    }
    virtual RectF rightServiceRect(float dC = DC)
    {
        RectF r = client();
        RectF res = RectF(r.x1 - dC + 1, r.y0, r.x1, r.y1);
        return res -= rect().a;
    }
    virtual RectF topServiceRect(float dC = DC)
    {
        RectF r = client();
        RectF res = RectF(r.x0, r.y0, r.x1, r.y0 + dC - 1);
        return res -= rect().a;
    }
    virtual RectF bottomServiceRect(float dC = DC)
    {
        RectF r = client();
        RectF res = RectF(r.x0, r.y1 - dC + 1, r.x1, r.y1);
        return res -= rect().a;
    }

    virtual void add(View* v)
    {
        VIEW::add(v);
        if (container()) align();
    }
    virtual void remove(View* v)
    {
        VIEW::remove(v);
        if (container()) align();
    }
    virtual void remove(int i, int count)
    {
        VIEW::remove(i, count);
        if (container()) align();
    }
    RectF grect() const { return rect() + offs(); }
    RectF gclient() const { return client() + offs(); }
    void grect(const RectF& grect) { rect(grect - offs()); }
    void gclient(const RectF& gclient) { client(gclient - offs()); }
    void disableResize(bool dR) { disableResizeL(dR); disableResizeT(dR); disableResizeR(dR); disableResizeB(dR); }
    void disableService(bool dR) { disableServiceL(dR); disableServiceT(dR); disableServiceR(dR); disableServiceB(dR); }
    void disableServiceLT(bool dR) { disableServiceL(dR); disableServiceT(dR); }
    void disableScroll(bool dR) { disableHScroll(dR); disableVScroll(dR); }
    void disableHScroll(bool dR) { disableServiceB(dR); }
    void disableVScroll(bool dR) { disableServiceR(dR); }
    void disableActiveLines(bool al) { disableHActiveLines(al); disableVActiveLines(al); }
    void limitActiveLines(bool al) { limitHActiveLines(al); limitVActiveLines(al); }

    void colorGrad(const RGBAColor& colorGrad, int dc = 10);

    void setShadow(float intensity, const Vector2F& shadowOffset) { _shadowIntensity = intensity; _shadowOffset = shadowOffset; }
    RGBAColor* backgroundGradient() { return _backgroundGradient; }
    bool active() const { return _flags.get(0); }
    View* getFirst() const;
    View* getService() const;
    void active(bool active, bool correct = true, bool dir = true);
    View* main() const;

    bool inRect(const Vector2F& v) const { return grect().in(v); }
    bool inClient(const Vector2F& v) const { return client().in(v); }
    bool inRect(float x, float y) const { return inRect(Vector2F(x, y)); }
    bool inClient(float x, float y) const { return inClient(Vector2F(x, y)); }
    bool isVisible(const Vector2F& p, View* v) const { return main()->pointInInternal(p, nullptr, false, main()->client()) == v; }
    View* pointIn(const Vector2F& p, View* exclude, bool onlyGroup) const { return main()->pointInInternal(p, exclude, onlyGroup, main()->client()); }
    virtual PointPositionResult pointPositionOut(const Vector2F& p, float dc = DCBorder) const { return main()->pointPositionOutInternal(p, dc, main()->client()); }
    virtual PointPositionResult pointPositionIn(const Vector2F& p, float dc = DCBorder, bool inClient = true) const { return main()->pointPositionInInternal(p, dc, main()->client(), inClient); }
    void diralignMin(bool alignMin) { _flags.set(4, alignMin); }
    virtual void setInvisibleTempWindows(View* exclude) const;

    virtual void align();
    virtual Vector2F autoSize() const;
    virtual RectF autoRect() const;
    virtual void setAutoRect();
    virtual void reCalcRects();
    virtual void reAlign();

    virtual void setAnchors(const RectF& oldRect);
    virtual LinkedArray drawArray() const;
    virtual LinkedArray eventArray() const;
    virtual void changeRoot(View* newRoot, Vector2F p = -1);
    virtual int activeIndex();
    virtual bool canActive() { return canEvent() && !disableFocus(); }
    virtual bool canEvent() { return rect() && visible() && enabled(); }
    virtual bool activeNext(int dc, bool correct = true, bool dir = true, bool circle = false);
    virtual bool activeNextString(int dc, bool correct = true, bool dir = true, bool circle = false);

    View* pointInInternal(const Vector2F& p, View* exclude, bool onlyGroup, const RectF& client) const;
    virtual void correctPointPositionOut(PointPosition& pp) const;
    virtual void correctPointPositionIn(PointPosition& pp) const;
    virtual PointPositionResult pointPositionOutInternal(const Vector2F& p, float dc, const RectF& client) const;
    virtual PointPositionResult pointPositionInInternal(const Vector2F& p, float dc, const RectF& client, bool inClient) const;
    virtual void correctViewHieractly();
    virtual void correctView();
    virtual void beforeRemove();
    virtual void disableGroupAll(bool dg);
    virtual View* getContext();

public:
    virtual void drawShadow();
    virtual void drawBackground();
    virtual void drawBorder();
    virtual void drawText();
    virtual void drawBefore() {}
    virtual void drawAfter() {}
    virtual void draw(const RectF& parentClip);
    virtual void draw() { draw(main()->rect()); }

public:
    void drawImage(ImageData* imageData, float x, float y, ImageAlign align, unsigned char alpha = 255, RGBAColor colorKey = 0, float threshold = 0.1f) const;
    void drawImage(ImageData* image, Vector2F pos, ImageAlign align = iaScale, unsigned char alpha = 255, RGBAColor colorKey = 0, float threshold = 0.1f) const { drawImage(image, pos.x, pos.y, align, alpha, colorKey, threshold); }
    static void getImageSize(GLuint textureId, int& width, int& height)
    {
        glBindTexture(GL_TEXTURE_2D, textureId);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
    }

public:
    View* clone() const { return (View*)VIEW::clone(); }
    virtual void copyFields(const void* ptr) override;
    virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
    virtual bool loadFields(JSONData* data, LS2Array* classes) override;

public:
    virtual void onTick() { IFEVENT(onTick) }
    virtual void onChange() { IFEVENT(onChange) }
    virtual void onOperBegin() { IFEVENT(onOperBegin) }
    virtual void onOperEnd() { IFEVENT(onOperEnd) }
    virtual void onMouseEnter() { IFEVENT(onMouseEnter) }
    virtual void onMouseLeave() { IFEVENT(onMouseLeave) }
    virtual void onMouseMove() { IFEVENT(onMouseMove) }
    virtual void onMouseRightPressed() { IFEVENT(onMouseRightPressed) }
    virtual void onMouseMiddlePressed() { IFEVENT(onMouseMiddlePressed) }
    virtual void onMouseLeftReleased() { IFEVENT(onMouseLeftReleased) }
    virtual void onMouseRightReleased() { IFEVENT(onMouseRightReleased) }
    virtual void onMouseMiddleReleased() { IFEVENT(onMouseMiddleReleased) }
    virtual void onMouseDoubleClick() { IFEVENT(onMouseDoubleClick) }
    virtual void onKeyReleased() { IFEVENT(onKeyReleased) }
    virtual void onService() { IFEVENT(onService) }
    virtual void onEnter() { IFEVENT(onEnter) }
    virtual void onLeave() { IFEVENT(onLeave) }
    virtual void onOperProcess() { IFEVENT(onOperProcess) }
    virtual void onOperTick() { IFEVENT(onOperTick) }
    virtual void onMouseLeftPressed() { IFEVENT(onMouseLeftPressed) }
    virtual void onMouseScroll() { IFEVENT(onMouseScroll) }
    virtual void onCharInput() { IFEVENT(onCharInput) }
    virtual void onKeyPressed() { IFEVENT(onKeyPressed) }

    virtual void onTickInternal() {}
    virtual void onChangeInternal() {}
    virtual void onOperBeginInternal() {}
    virtual void onOperEndInternal() {}
    virtual void onMouseEnterInternal() {}
    virtual void onMouseLeaveInternal() {}
    virtual void onMouseMoveInternal() {}
    virtual void onMouseRightPressedInternal() { event().handled = true; }
    virtual void onMouseMiddlePressedInternal() { event().handled = true; }
    virtual void onMouseLeftReleasedInternal() { event().handled = true; }
    virtual void onMouseRightReleasedInternal() { event().handled = true; }
    virtual void onMouseMiddleReleasedInternal() { event().handled = true; }
    virtual void onMouseDoubleClickInternal();
    virtual void onKeyReleasedInternal() {}
    virtual void onServiceInternal();
    virtual void onEnterInternal();
    virtual void onLeaveInternal();
    virtual void onOperProcessInternal();
    virtual void onOperTickInternal();
    virtual void onMouseLeftPressedInternal();
    virtual void onMouseScrollInternal();
    virtual void onCharInputInternal();
    virtual void onKeyPressedInternal();

public:
    virtual RectF area();
    virtual float pointByPosX(float pos);
    virtual float posByPointX(float point);
    virtual float pointByPosY(float pos);
    virtual float posByPointY(float point);

public:
    virtual RectF clientRect() const;
    virtual void parallTableSync(int idx);
    virtual void alignTableSync(int idx1, int idx2);
    int index() const { return root() ? root()->find((View*)this) : -1; }
    Event& event() const;
    int lcount() { return _value && _value->_lines ? _value->_lines->count() : 0; }
    int lcount(int str) { return str >= 0 && str < lcount() ? _value->_lines->at(str)->count() : 0; }
    virtual RectF positionRect(Vector2I pos) const;
    virtual Vector2I position(Vector2F pos) const;
    Vector2F position(Vector2I pos) const;
    Vector2F positionEnd(Vector2I pos) const;
    bool isInvSelected() const { return selEnd().y < selStart().y || selEnd().y == selStart().y && selEnd().x < selStart().x; }
    bool isSelected() const { return selEnd().x != selStart().x || selEnd().y != selStart().y; }
    Lines* lines() { return value()->lines(); }
    virtual float lineHeight() const;
    virtual void scrollTo();
    virtual void clearSel() { selStart(selEnd()); }
    virtual void checkSel();
    virtual Uint32 getCurr(int dx = 0, int dy = 0);
    Vector2I addStrRowLR(Vector2I a, int d);
    virtual bool addSelEndLR(int row);
    Vector2I addStrRowUD(Vector2I a, int d);
    virtual bool addSelEndUD(int str);
    virtual void leftKey();
    virtual void rightKey();
    virtual void upKey();
    virtual void downKey();
    virtual void pageUpKey();
    virtual void pageDownKey();
    virtual void homeKey();
    virtual void endKey();
    virtual void delSelected();
    virtual void blockSet(ustring text, Vector2I from);
    virtual void fromClipboard();
    virtual void toClipboard();
    virtual void cKey();
    virtual void vKey();
    virtual void insKey();
    virtual void zKey();
    virtual void yKey();
    virtual void tabKey();
    virtual void invertBoolData();
    virtual void kKey();
    virtual void delKey();
    virtual void charKey();
    virtual void enterKey();
    virtual void backSpaceKey();
END(View)

BEGIN(VScroll, public View)
public:
    VScroll();
    virtual RectF rect() const override { return root() ? root()->rightServiceRect(root()->serviceSize()) : ERectF; }
    virtual void rect(const RectF&) override {}
    virtual void onMouseLeaveInternal();
    virtual void onMouseLeftPressedInternal() override;
    virtual void onOperProcessInternal() override;
    virtual void drawAfter() override;
END(VScroll)

void VScroll::onMouseLeaveInternal()
{
    View* r = root();
    View* pa = window.prevActive();
    if (pa)
    {
        pa->active(true, false);
        window.prevActive(nullptr);
    }
    if (window.active() == this) window.active(r);
    if (window.prevActive() == this) window.prevActive(nullptr);
    if (r) r->remove(this); else tagFree(this);
    window.isService(false);
}

void VScroll::onMouseLeftPressedInternal()
{
    if (!root()) return;
    RectF r = gclient();
    Event& e = event();
    float p = (e.mouseY - r.a.y) / (r.b.y - r.a.y + 1);
    if (p < 0.0f) p = 0.0f; else if (p > 1.0f) p = 1.0f;
    root()->parallY(round(root()->pointByPosY(p)));
    e.handled = true;
}

VScroll::VScroll()
{
    service(true);
    disableService(true);
    disableGroup(true);
    disableResize(true);
    disableMove(true);
    showGradient(true);
    disableCurParX(true);
    disableCurParY(true);
    colorGrad(RGBAColor(128, 100, 155, 100));
    borderStyle(bsNone);
}

void VScroll::onOperProcessInternal()
{
    if (!root()) return;
    RectF r = gclient();
    Event& e = event();
    float p = (e.mouseY - r.a.y) / (r.b.y - r.a.y + 1);
    if (p < 0.0f) p = 0.0f; else if (p > 1.0f) p = 1.0f;
    root()->parallY(round(root()->pointByPosY(p)));
    e.handled = true;
}

void VScroll::drawAfter()
{
    if (!root()) return;
    float p = root()->posByPointY(root()->parallY());
    RectF r = gclient();
    float dc = root()->serviceSize() / 2;
    float y = r.a.y + p * (r.b.y - r.a.y + 1);
    RectF rr(r.a.x, y - dc, r.b.x, y + dc);
    window.drawRectGrad(rr, _backgroundGradient);
}

BEGIN(HScroll, public View)
public:
    HScroll();
    virtual RectF rect() const override { return root() ? root()->bottomServiceRect(root()->serviceSize()) : ERectF; }
    virtual void rect(const RectF&) override {}
    virtual void onMouseLeaveInternal();
    virtual void onMouseLeftPressedInternal() override;
    virtual void onOperProcessInternal() override;
    virtual void drawAfter() override;
END(HScroll)

void HScroll::onMouseLeaveInternal()
{
    View* r = root();
    View* pa = window.prevActive();
    if (pa)
    {
        pa->active(true, false);
        window.prevActive(nullptr);
    }
    if (window.active() == this) window.active(r);
    if (window.prevActive() == this) window.prevActive(nullptr);
    if (r) r->remove(this); else tagFree(this);
    window.isService(false);
}

void HScroll::onMouseLeftPressedInternal()
{
    if (!root()) return;
    RectF r = gclient();
    Event& e = event();
    float p = (e.mouseX - r.a.x) / (r.b.x - r.a.x + 1);
    if (p < 0.0f) p = 0.0f; else if (p > 1.0f) p = 1.0f;
    root()->parallX(round(root()->pointByPosX(p)));
    e.handled = true;
}

HScroll::HScroll()
{
    service(true);
    disableService(true);
    disableGroup(true);
    disableResize(true);
    disableMove(true);
    showGradient(true);
    disableCurParX(true);
    disableCurParY(true);
    colorGrad(RGBAColor(128, 100, 155, 100));
    borderStyle(bsNone);
}

void HScroll::onOperProcessInternal()
{
    if (!root()) return;
    RectF r = gclient();
    Event& e = event();
    float p = (e.mouseX - r.a.x) / (r.b.x - r.a.x + 1);
    if (p < 0.0f) p = 0.0f; else if (p > 1.0f) p = 1.0f;
    root()->parallX(round(root()->pointByPosX(p)));
    e.handled = true;
}

void HScroll::drawAfter()
{
    if (!root()) return;
    float p = root()->posByPointX(root()->parallX());
    RectF r = gclient();
    float dc = root()->serviceSize() / 2;
    float x = r.a.x + p * (r.b.x - r.a.x + 1);
    RectF rr(x - dc, r.a.y, x + dc, r.b.y);
    window.drawRectGrad(rr, _backgroundGradient);
}

BEGIN(LeftPanel, public View)
public:
    LeftPanel();
    virtual RectF rect() const override { return root() ? root()->leftServiceRect(root()->serviceSize()) : ERectF; }
    virtual void rect(const RectF&) override {}
    virtual void onMouseLeaveInternal();
END(LeftPanel)

LeftPanel::LeftPanel()
{
    service(true);
    disableService(true);
    disableGroup(true);
    disableResize(true);
    disableMove(true);
    showGradient(true);
    disableCurParX(true);
    disableCurParY(true);
    colorGrad(RGBAColor(128, 100, 155, 100));
    borderStyle(bsNone);
}

void LeftPanel::onMouseLeaveInternal()
{
    View* r = root();
    if (window.active() == this) window.active(r);
    if (r) r->remove(this); else tagFree(this);
    window.isService(false);
}

BEGIN(TopPanel, public View)
public:
    TopPanel();
    virtual RectF rect() const override { return root() ? root()->topServiceRect(root()->serviceSize()) : ERectF; }
    virtual void rect(const RectF&) override {}
    virtual void onMouseLeaveInternal();
END(TopPanel)

TopPanel::TopPanel()
{
    service(true);
    disableService(true);
    disableGroup(true);
    disableResize(true);
    disableMove(true);
    showGradient(true);
    disableCurParX(true);
    disableCurParY(true);
    colorGrad(RGBAColor(128, 100, 155, 100));
    borderStyle(bsNone);
}

void TopPanel::onMouseLeaveInternal()
{
    View* r = root();
    if (window.active() == this) window.active(r);
    if (r) r->remove(this); else tagFree(this);
    window.isService(false);
}

View* View::getContext()
{
    View* v = this;
    while (true)
    {
        if (v->context()) return v->context();
        v = v->root();
        if (!v) break;
    }
    return nullptr;
}

RectF View::area()
{
    RectF r = ERectF;
    if (editView())
    {
        if (!_value) return r;
        Lines* l = _value->_lines;
        int lc = l ? l->count() : 0;
        if (!lc) return r;
        r.a = 0;
        float h = lineHeight() + interval();
        r.h(h * lc);
        int maxc = -1;
        RectF rr = tr.symbolRect(L'Щ', 0, 0, *_fontName, _fontSize, _fontStyle);
        for (int i = 0, c = l->count(); i < c; i++)
        {
            ustring* s = l->at(i);
            maxc = std::max(s->count(), maxc);
        }
        r.w(rr.w() * maxc);
    }
    for (int i = 0, c = count(); i < c; i++)
    {
        View* v = at(i);
        RectF rr = v->rect();
        if (!v->visible() || !rr || v->service()) continue;
        if (r) r |= rr; else r = rr;
    }
    return r;
}

float View::pointByPosX(float pos)
{
    if (pos < 0.0f) pos = 0.0f; else if (pos > 1.0f) pos = 1.0f;
    RectF a = area();
    float ax, bx;
    bx = 0;
    ax = -a.w() + 1;
    return ax * pos + bx;
}

float View::pointByPosY(float pos)
{
    if (pos < 0.0f) pos = 0.0f; else if (pos > 1.0f) pos = 1.0f;
    RectF a = area();
    float ay, by;
    by = 0.0f;
    ay = -a.h() + 1;
    return ay * pos + by;
}

float View::posByPointX(float point)
{
    RectF a = area();
    float ax, bx;
    bx = 0;
    ax = -1.0f / (a.w() - 1);
    float res = ax * point + bx;
    if (res < 0.0f) res = 0.0f; else if (res > 1.0f) res = 1.0f;
    return res;
}

float View::posByPointY(float point)
{
    RectF a = area();
    float ay, by;
    by = 0;
    ay = -1.0f / (a.h() - 1);
    float res = ay * point + by;
    if (res < 0.0f) res = 0.0f; else if (res > 1.0f) res = 1.0f;
    return res;
}

void View::onServiceInternal()
{
    switch (event().oper.pointPosition)
    {
    case ppServiceRight:
        add(new VScroll);
        break;
    case ppServiceBottom:
        add(new HScroll);
        break;
    case ppServiceLeft:
        add(new LeftPanel);
        break;
    case ppServiceTop:
        add(new TopPanel);
        break;
    }
}

void GLWindow::handleResize(float width, float height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, (GLsizei)width, (GLsizei)height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    _main->rect(RectF(1, 1, _width - 1, _height - 1));
    draw();
    swapBuffers();
}

void View::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
    VIEW::saveFields(buffer, tab, classes);
    saveRectF(buffer, tab, "rect", _rect);
    saveRGB(buffer, tab, "backgroundGradient0", _backgroundGradient[0]);
    saveRGB(buffer, tab, "backgroundGradient1", _backgroundGradient[1]);
    saveRGB(buffer, tab, "backgroundGradient2", _backgroundGradient[2]);
    saveRGB(buffer, tab, "backgroundGradient3", _backgroundGradient[3]);
    saveVector2F(buffer, tab, "parall", _parall);
    saveClass<BitArray>(buffer, tab, "flags", _flags, classes);
    saveInt(buffer, tab, "borderStyle", (int)_borderStyle);
    saveClass<ImageData*>(buffer, tab, "image", _image, classes);
    saveInt(buffer, tab, "alpha", (int)_alpha);
    saveRGB(buffer, tab, "colorKey", _colorKey);
    saveDouble(buffer, tab, "threshold", (double)_threshold);
    saveInt(buffer, tab, "imageAlign", (int)_imageAlign);
    saveInt(buffer, tab, "anchors", (int)_anchors);
    saveDouble(buffer, tab, "interval", (double)interval());
    saveRGB(buffer, tab, "color", _color);
    saveRGB(buffer, tab, "lightBorderColor", _lightBorderColor);
    saveRGB(buffer, tab, "darkBorderColor", _darkBorderColor);
    saveRGB(buffer, tab, "activeBorderColor", _activeGroundColor);
    saveRGB(buffer, tab, "disableBorderColor", _disableGroundColor);
    saveRGB(buffer, tab, "EOLnColor", _EOLnColor);
    saveDouble(buffer, tab, "shadowIntensity", (double)_shadowIntensity);
    saveVector2F(buffer, tab, "shadowOffset", _shadowOffset);
    DataValue::saveFields(buffer, tab, classes);
    saveInt(buffer, tab, "hAlign", (int)_hAlign);
    saveInt(buffer, tab, "vAlign", (int)_vAlign);
    saveVector2I(buffer, tab, "selStart", _selStart);
    saveVector2I(buffer, tab, "selEnd", _selEnd);
    saveClass<ustring*>(buffer, tab, "fontName", _fontName, classes);
    saveInt(buffer, tab, "fontStyle", _fontStyle);
    saveInt(buffer, tab, "fontSize", _fontSize);
    saveRGB(buffer, tab, "fontColor", _fontColor);
    saveClass<View*>(buffer, tab, "item", _item, classes);
    saveClass<View*>(buffer, tab, "context", _context, classes);
}

bool View::loadFields(JSONData* data, LS2Array* classes)
{
    if (!VIEW::loadFields(data, classes)) return false;
    if (!loadRectF(_rect, data, "rect")) return false;
    if (!loadRGB(_backgroundGradient[0], data, "backgroundGradient0")) return false;
    if (!loadRGB(_backgroundGradient[1], data, "backgroundGradient1")) return false;
    if (!loadRGB(_backgroundGradient[2], data, "backgroundGradient2")) return false;
    if (!loadRGB(_backgroundGradient[3], data, "backgroundGradient3")) return false;
    if (!loadVector2F(_parall, data, "parall")) return false;
    if (!loadClass<BitArray>(_flags, data, "flags", classes)) return false;
    if (!loadInt((int&)_borderStyle, data, "borderStyle")) return false;
    ImageData* im;
    if (!loadClass<ImageData*>(im, data, "image", classes)) return false;
    tagSet(&_image, im);
    int a; if (!loadInt(a, data, "alpha")) return false; _alpha = (unsigned char)a;
    if (!loadRGB(_colorKey, data, "colorKey")) return false;
    if (!loadFloat(_threshold, data, "threshold")) return false;
    if (!loadInt((int&)_imageAlign, data, "imageAlign")) return false;
    if (!loadInt((int&)_anchors, data, "anchors")) return false;
    if (!loadFloat(_interval, data, "interval")) return false;
    if (!loadRGB(_color, data, "color")) return false;
    if (!loadRGB(_lightBorderColor, data, "lightBorderColor")) return false;
    if (!loadRGB(_darkBorderColor, data, "darkBorderColor")) return false;
    if (!loadRGB(_activeGroundColor, data, "activeBorderColor")) return false;
    if (!loadRGB(_disableGroundColor, data, "disableBorderColor")) return false;
    if (!loadRGB(_EOLnColor, data, "EOLnColor")) return false;
    if (!loadFloat(_shadowIntensity, data, "shadowIntensity")) return false;
    if (!loadVector2F(_shadowOffset, data, "shadowOffset")) return false;
    if (!DataValue::loadFields(data, classes)) return false;
    if (!loadInt((int&)_hAlign, data, "hAlign")) return false;
    if (!loadInt((int&)_vAlign, data, "vAlign")) return false;
    if (!loadVector2I(_selStart, data, "selStart")) return false;
    if (!loadVector2I(_selEnd, data, "selEnd")) return false;
    ustring* fn;
    if (!loadClass<ustring*>(fn, data, "fontName", classes)) return false;
    tagSet(&_fontName, fn);
    if (!loadInt(_fontStyle, data, "fontStyle")) return false;
    if (!loadInt(_fontSize, data, "fontSize")) return false;
    if (!loadRGB(_fontColor, data, "fontColor")) return false;
    View* v;
    if (!loadClass<View*>(v, data, "item", classes)) return false;
    tagSet(&_item, v);
    if (!loadClass<View*>(v, data, "context", classes)) return false;
    tagSet(&_context, v);
    return true;
}

void View::copyFields(const void* ptr)
{
    VIEW::copyFields(ptr);
    View* v = (View*)ptr;
    _rect = v->_rect;
    _backgroundGradient[0] = v->_backgroundGradient[0];
    _backgroundGradient[1] = v->_backgroundGradient[1];
    _backgroundGradient[2] = v->_backgroundGradient[2];
    _backgroundGradient[3] = v->_backgroundGradient[3];
    _parall = v->_parall;
    _flags = v->_flags;
    _borderStyle = v->_borderStyle;
    _image = v->_image;
    _alpha = v->_alpha;
    _colorKey = v->_colorKey;
    _threshold = v->_threshold;
    _imageAlign = v->_imageAlign;
    _anchors = v->_anchors;
    _interval = v->_interval;
    _color = v->_color;
    _lightBorderColor = v->_lightBorderColor;
    _darkBorderColor = v->_darkBorderColor;
    _activeGroundColor = v->_activeGroundColor;
    _disableGroundColor = v->_disableGroundColor;
    _EOLnColor = v->_EOLnColor;
    _shadowIntensity = v->_shadowIntensity;
    _shadowOffset = v->_shadowOffset;
    DataValue::copyFields(v);
    _hAlign = v->_hAlign;
    _vAlign = v->_vAlign;
    _selStart = v->_selStart;
    _selEnd = v->_selEnd;
    tagSet(&_fontName, v->_fontName);
    _fontStyle = v->_fontStyle;
    _fontSize = v->_fontSize;
    _fontColor = v->_fontColor;
    tagSet(&_item, v->_item ? v->_item->clone() : nullptr);
    tagSet(&_context, v->_context ? v->_context->clone() : nullptr);
}

void View::active(bool active, bool correct, bool dir)
{
    int c;
    bool f = true;
    if (active)
    {
        View* v = window.active();
        if (this == v) return;
        LinkedArray oldArray;
        View *oldActive;
        while (f && v && (c = v->count()))
        {
            f = false;
            for (int i = 0; i < c; i++)
            {
                View* vv = v->at(i);
                if (vv && vv->_flags.get(0)) { f = true; v = vv; break; }
            }
        }
        oldActive = v;
        while (v)
        {
            oldArray.insert(0, v);
            v = v->root();
        }
        v = this;
        while (v && v->count())
        {
            View* vv = nullptr;
            for (int c = v->count(), i = dir ? 0 : c - 1, di = dir ? 1 : -1; i >= 0 && i < c; i += di)
            {
                View* cv = v->at(i);
                if (cv->visible() && cv->rect())
                {
                    vv = cv;
                    break;
                }
            }
            if (!vv) break;
            v = vv;
        }
        LinkedArray newArray;
        while (v)
        {
            newArray.insert(0, v);
            v = v->root();
        }
        int oc = oldArray.count();
        int nc = newArray.count();
        if (service() && !window.prevActive()) window.prevActive(window.active());
        bool wasThis = false;
        View* vv = nullptr;
        for (int i = std::max(oc, nc) - 1; i >= 0; i--)
        {
            View* ov = i < oc ? (View*)oldArray.at(i) : nullptr;
            View* nv = i < nc ? (View*)newArray.at(i) : nullptr;
            if (ov == nv && wasThis) break;
            if (ov && !ov->disableFocus())
            {
                if (ov->visible() && ov->enabled() && ov->rect())
                {
                    if (ov->_flags.get(0))
                    {
                        ov->_flags.set(0, false);
                        ov->onLeave();
                    }
                }
                else ov->_flags.set(0, false);
            }
            if (nv && !nv->disableFocus())
            {
                if (nv->visible() && nv->enabled() && nv->rect())
                {
                    if (!wasThis && nv->editView()) vv = nv;
                    window.active(nv);
                    if (!nv->_flags.get(0))
                    {
                        nv->_flags.set(0, true);
                        nv->onEnter();
                    }
                }
                else nv->_flags.set(0, true);
            }
            if (nv == this) wasThis = true;
        }
        if (!vv)
        {
            v = (View*)newArray.at(newArray.count() - 1);
            while (v && !(v->visible() && v->enabled() && v->rect() && !v->disableFocus())) v = v->root();
        }
        else v = vv;
        window.active(v);
        if (v && v != oldActive && correct) v->correctViewHieractly();
    }
    else
    {
        View* v = window.active();
        while (f && v && (c = v->count()))
        {
            f = false;
            for (int i = 0; i < c; i++)
            {
                View* vv = v->at(i);
                if (vv && vv->active()) { f = true; v = vv; break; }
            }
        }
        while (v)
        {
            v->_flags.set(0, false);
            if (v->visible() && v->enabled() && v->rect()) v->onLeave();
            v = v->root();
        }
        window.active(nullptr);
    }
    event().handled = false;
}

void View::correctViewHieractly()
{
    View* r = this;
    while (r)
    {
        if (r->rect() && r->enabled() && r->visible() && r->active())
        {
            if (!r->disableCorrectView()) r->correctView();
            if (editView()) r->scrollTo();
        }
        r = r->root();
    }
}

void View::correctView()
{
    if (disableCorrectView()) return;
    View* root = this->root();
    if (!root) return;
    RectF c = grect(), r = clientRect();
    float dx = 0.0f, dy = 0.0f;
    if (c.b.x > r.b.x) dx += r.b.x - c.b.x;
    if (c.a.x + dx < r.a.x) dx += r.a.x - c.a.x - dx;
    if (c.b.y > r.b.y) dy += r.b.y - c.b.y;
    if (c.a.y + dy < r.a.y) dy += r.a.y - c.a.y - dy;
    if (dx != 0.0f || dy != 0.0f)
    {
        Vector2F par = root->parall();
        root->parall(Vector2F(par.x + dx, par.y + dy));
    }
}

void View::changeRoot(View* newRoot, Vector2F p)
{
    if (!newRoot) return;
    View* r = root();
    if (r == newRoot)
    {
        if (!newRoot->container() || p <= -1);
        else
        {
            int i = 0;
            p -= offs();
            tagLink(this);
            ((VIEW*)newRoot)->remove(this);
            int c = newRoot->count();
            if (newRoot->alignHoriz())
            {
                for (; i < c; i++)
                {
                    View* v = dynamic_cast<View*>(newRoot->at(i));
                    if (p.x >= v->rect().a.x) break;
                }
            }
            else
            {
                for (; i < c; i++)
                {
                    View* v = dynamic_cast<View*>(newRoot->at(i));
                    if (p.y >= v->rect().a.y) break;
                }
            }
            ((VIEW*)newRoot)->insert(i, this);
            tagFree(this);
        }
        return;
    }
    View* x = this;
    RectF oldRect = grect();
    tagLink(this);
    if (r) r->remove(this);
    if (!newRoot->container() || p <= -1) ((VIEW*)newRoot)->add(this);
    else
    {
        int i = 0;
        ((VIEW*)newRoot)->add(this);
        p -= offs();
        ((VIEW*)newRoot)->remove(this);
        int c = newRoot->count();
        if (newRoot->alignHoriz())
        {
            for (; i < c; i++)
            {
                View* v = dynamic_cast<View*>(newRoot->at(i));
                if (v->rect().a.x > p.x) break;
            }
        }
        else
        {
            for (; i < c; i++)
            {
                View* v = dynamic_cast<View*>(newRoot->at(i));
                if (v->rect().a.y > p.y) break;
            }
        }
        ((VIEW*)newRoot)->insert(i, this);
    }
    tagFree(this);
    grect(oldRect);
    if (active())
    {
        LinkedArray oldActive;
        x = r;
        while (x)
        {
            oldActive.insert(0, x);
            x = x->root();
        }
        LinkedArray newActive;
        x = root();
        while (x)
        {
            newActive.insert(0, x);
            x = x->root();
        }
        int i = 0, c = std::min(newActive.count(), oldActive.count());
        while (i < c && newActive.at(i) == oldActive.at(i)) i++;
        int j = std::max(newActive.count(), oldActive.count()) - 1;
        int k = oldActive.count() - 1;
        for (; k >= i; k--) if (window.active() == oldActive.at(k)) window.active(nullptr);
        for (; j >= i; j--)
        {
            View* v = (View*)oldActive.at(j);
            if (v) v->_flags.set(0, false);
            if (v && v->visible() && v->enabled() && v->rect()) v->onLeave();
            v = (View*)newActive.at(j);
            if (v) v->_flags.set(0, true);
            if (v && v->visible() && v->enabled() && v->rect())
            {
                if (!window.active()) window.active(v);
                v->onEnter();
            }
        }
    }
}

void View::align()
{
    if (!container()) return;
    RectF r = rect();
    if (!r) return;
    RectF c = client();
    if (!c) return;
    float kx = 1.0f, ky = 1.0f, x = 0, y = 0;
    LinkedArray array;
    for (int i = 0, cc = count(); i < cc; i++)
    {
        View* v = at(i);
        if (v->disableAlign() || v->service()) continue;
        if (!v->visible() && !v->alignUnvisible()) continue;
        array.add(v);
    }
    int cnt = array.count();
    if (!cnt) return;
    if (cnt && alignProp())
    {
        Vector2F size = autoSize();
        RectF dR = r - c;
        size += dR.a - dR.b;
        float freesize = interval() * (cnt - 1);
        if (alignHoriz())
        {
            for (int i = 0; i < cnt; i++)
            {
                View* v = (View*)array.at(i);
                if (v->disableHProp()) freesize += v->rect().w();
            }
            kx = size.x < 1.0f ? 1.0f : (c.w() - freesize) / (size.x - freesize);
        }
        else
        {
            for (int i = 0; i < cnt; i++)
            {
                View* v = (View*)array.at(i);
                if (v->disableVProp()) freesize += v->rect().h();
            }
            ky = size.y < 1.0f ? 1.0f : (c.h() - freesize) / (size.y - freesize);
        }
    }
    RectF* rects = new RectF[cnt];
    float x0 = c.x0 - r.x0, y0 = c.y0 - r.y0;
    if (alignRB())
    {
        if (alignHoriz()) x0 += c.w(); else y0 += c.h();
        for (int i = cnt - 1; i >= 0; i--)
        {
            View* v = (View*)array.at(i);
            RectF rr = v->rect();
            Vector2F as = rr ? rr.s() : v->autoSize();
            Vector2F ms = v->minSize();
            RectF& r = rects[i];
            if (alignHoriz())
            {
                r.x1 = x0 + x - 1.0f;
                float dx = round(as.x * (v->disableHProp() ? 1.0f : kx));
                if (dx < ms.x) dx = ms.x;
                x -= dx;
                r.x0 = x0 + x;
                if (alignMin()) y = i ? std::min(y, as.y) : as.y; else y = i ? std::max(y, as.y) : as.y;
                r.y0 = y0;
                r.y1 = y0 + as.y - 1.0f;
                x -= interval();
            }
            else
            {
                r.y0 = y0 + y - 1.0f;
                float dy = round(as.y * (v->disableVProp() ? 1.0f : ky));
                if (dy < ms.y) dy = ms.y;
                y -= dy;
                r.y0 = y0 + y;
                if (alignMin()) x = i ? std::min(x, as.x) : as.x; else x = i ? std::max(x, as.x) : as.x;
                r.x0 = x0;
                r.x1 = x0 + as.x - 1.0f;
                y -= interval();
            }
        }
    }
    else
    {
        for (int i = 0; i < cnt; i++)
        {
            View* v = (View*)array.at(i);
            RectF rr = v->rect();
            Vector2F as = rr ? rr.s() : v->autoSize();
            Vector2F ms = v->minSize();
            RectF& r = rects[i];
            if (alignHoriz())
            {
                r.x0 = x0 + x;
                float dx = round(as.x * (v->disableHProp() ? 1.0f : kx));
                if (dx < ms.x) dx = ms.x;
                x += dx;
                r.x1 = x0 + x - 1.0f;
                if (alignMin()) y = i ? std::min(y, as.y) : as.y; else y = i ? std::max(y, as.y) : as.y;
                r.y0 = y0;
                r.y1 = y0 + as.y - 1.0f;
                x += interval();
            }
            else
            {
                r.y0 = y0 + y;
                float dy = round(as.y * (v->disableVProp() ? 1.0f : ky));
                if (dy < ms.y) dy = ms.y;
                y += dy;
                r.y1 = y0 + y - 1.0f;
                if (alignMin()) x = i ? std::min(x, as.x) : as.x; else x = i ? std::max(x, as.x) : as.x;
                r.x0 = x0;
                r.x1 = x0 + as.x - 1.0f;
                y += interval();
            }
        }
    }
    if (alignClient()) { if (alignHoriz()) y = c.h(); else x = c.w(); }
    for (int i = 0; i < cnt; i++)
    {
        RectF& r = rects[i];
        View* v = (View*)array.at(i);
        if (v->alignBorder()) { if (alignHoriz()) r.y1 = r.y0 + y - 1.0f; else r.x1 = r.x0 + x - 1.0f; }
    }
    for (int i = 0; i < cnt; i++)
    {
        View* v = (View*)array.at(i);
        v->rect(rects[i]);
    }
    delete[] rects;
}

void View::disableGroupAll(bool dg)
{
    for (int i = 0, c = count(); i < c; i++) at(i)->disableGroupAll(dg);
    disableGroup(dg);
}

RectF View::autoRect() const
{
    return RectF(Z_V2F, autoSize());
}

void View::setAutoRect()
{
    if (this != main())
    {
        Vector2F a = rect().a;
        rect(RectF(a, a + autoSize() - 1));
    }
}

Vector2F View::autoSize() const
{
    if (!container())
    {
        if (editView())
        {
            float h = lineHeight(), w = 100.0f;
            if (!multiLine())
            {
                ustring s = ((View*)this)->value()->asString();
                w = tr.textRect(s, 0, 0, *fontName(), fontSize(), fontStyle()).w();
            }
            else h = (h + interval()) * std::min(10, ((View*)this)->lines()->count() + 1) - interval();
            RectF r(0, 0, w - 1.0f, h - 1.0f);
            r = r.inSet(-margin());
            Vector2F ms = minSize();
            return { std::max(ms.x, r.w()), std::max(ms.y, r.h()) };
        }
        return minSize();
    }
    Vector2F size = minSize();
    float x = 0, y = 0;
    for (int i = 0, c = count(); i < c; i++)
    {
        View* v = at(i);
        if (v->service() || v->disableAlign() || (!v->visible() && !v->alignUnvisible())) continue;
        RectF rr = v->rect();
        Vector2F as = rr ? rr.s() : v->autoSize();
        if (alignHoriz())
        {
            x += as.x + interval();
            y = std::max(y, as.y);
        }
        else
        {
            y += as.y + interval();
            x = std::max(x, as.x);
        }
    }
    if (x || y) { if (alignHoriz()) x -= interval(); else y -= interval(); }
    RectF m = margin();
    size.x = std::max(x, size.x) + m.x0 + m.x1;
    size.y = std::max(y, size.y) + m.y0 + m.y1;
    return size;
}

void View::setAnchors(const RectF& oldRect)
{
    RectF newRect = rect();
    Vector2F dvLT = newRect.a - oldRect.a;
    Vector2F dvRB = newRect.b - oldRect.b;
    for (int i = 0, c = count(); i < count(); i++)
    {
        View* v = at(i);
        if (v->service() || !v->disableAlign()) continue;
        Uint32 an = v->anchors();
        if ((an & anLeft) != 0 && (an & anTop) != 0 && (an & anRight) == 0 && (an & anBottom) == 0) continue;
        RectF newR = v->rect();
        if ((an & anLeft) != 0)
        {
            if ((an & anRight) != 0) newR.x1 += dvRB.x - dvLT.x;
        }
        else
        {
            newR.x0 -= dvLT.x;
            newR.x1 -= dvLT.x;
            if ((an & anRight) != 0) newR.x1 += dvRB.x;
        }
        if ((an & anTop) != 0)
        {
            if ((an & anBottom) != 0) newR.y1 += dvRB.y - dvLT.y;
        }
        else
        {
            newR.y0 -= dvLT.y;
            newR.y1 -= dvLT.y;
            if ((an & anBottom) != 0) newR.y1 += dvRB.y;
        }
        v->rect(newR);
    }
}

LinkedArray View::drawArray() const
{
    LinkedArray res;
    View* a = nullptr;
    View* s = nullptr;
    int j = 0;
    if (drawBack())
    {
        for (int i = count() - 1; i >= 0; i--)
        {
            View* v = at(i);
            if (v->visible() && v->rect())
            {
                if (v->service()) s = v;
                else if (v->active()) a = v;
                else if (v->topWindow()) res.add(v);
                else { res.insert(j, v); j++; }
            }
        }
    }
    else
    {
        for (int i = 0, c = count(); i < c; i++)
        {
            View* v = at(i);
            if (v->visible() && v->rect())
            {
                if (v->service()) s = v;
                else if (v->active()) a = v;
                else if (v->topWindow()) res.add(v);
                else { res.insert(j, v); j++; }
            }
        }
    }
    if (a) { if (a->topWindow()) res.add(a); else res.insert(j, a); }
    if (s) res.add(s);
    return res;
}

LinkedArray View::eventArray() const
{
    LinkedArray r = drawArray();
    r.reverse();
    return r;
}

View* View::getService() const
{
    LinkedArray ea = eventArray();
    if (ea.count())
    {
        View* v = (View*)ea.at(0);
        if (v->service()) return v;
    }
    return nullptr;
}

View* View::pointInInternal(const Vector2F& p, View* exclude, bool onlyGroup, const RectF& client) const
{
    LinkedArray eA = eventArray();
    RectF thisClient = client & this->gclient();
    for (int i = 0, c = eA.count(); i < c; i++)
    {
        View* v = (View*)eA.at(i);
        if (!v->canEvent() || v == exclude) continue;
        RectF r = v->grect() & thisClient;
        if (r.in(p)) return v->pointInInternal(p, exclude, onlyGroup, r);
    }
    return ((View*)this)->canEvent() && grect().in(p) && (!onlyGroup || !disableGroup()) && this != exclude ? const_cast<View*>(this) : nullptr;
}

void View::correctPointPositionOut(PointPosition& pp) const
{
    View* r = root();
    if (r && r->container() && r->alignClient())
    {
        bool fh = r->alignHoriz() && (pp == ppLeft || ppRight);
        bool fv = !r->alignHoriz() && (pp == ppTop || ppBottom);
        if (!fh && !fv)
        {
            pp = ppNone;
            return;
        }
    }
    if (pp == ppLeftTop)
    {
        if (disableResizeL() && disableResizeT()) pp = ppNone;
        else if (disableResizeL()) pp = ppTop;
        else if (disableResizeT()) pp = ppLeft;
    }
    else if (pp == ppRightTop)
    {
        if (disableResizeR() && disableResizeT()) pp = ppNone;
        else if (disableResizeR()) pp = ppTop;
        else if (disableResizeT()) pp = ppRight;
    }
    else if (pp == ppRightBottom)
    {
        if (disableResizeR() && disableResizeB()) pp = ppNone;
        else if (disableResizeR()) pp = ppBottom;
        else if (disableResizeB()) pp = ppRight;
    }
    else if (pp == ppLeftBottom)
    {
        if (disableResizeL() && disableResizeB()) pp = ppNone;
        else if (disableResizeL()) pp = ppBottom;
        else if (disableResizeB()) pp = ppLeft;
    }
    else if (pp == ppLeft && disableResizeL() ||
        pp == ppTop && disableResizeT() ||
        pp == ppRight && disableResizeR() ||
        pp == ppBottom && disableResizeB()) pp = ppNone;
}

void View::correctPointPositionIn(PointPosition& pp) const
{
    if (pp == ppLeft && disableServiceL() ||
        pp == ppTop && disableServiceT() ||
        pp == ppRight && disableServiceR() ||
        pp == ppBottom && disableServiceB()) pp = ppNone;
    if (pp == ppLeft) pp = ppServiceLeft;
    else if (pp == ppTop) pp = ppServiceTop;
    else if (pp == ppRight) pp = ppServiceRight;
    else if (pp == ppBottom) pp = ppServiceBottom;
    if (pp == ppNone && (!disableMove() || !disableSelect())) pp = ppMove;
}

PointPositionResult View::pointPositionOutInternal(const Vector2F& p, float dc, const RectF& client) const
{
    LinkedArray eA = eventArray();
    for (int i = 0, c = eA.count(); i < c; i++)
    {
        View* v = dynamic_cast<View*>(eA.at(i));
        RectF r = v->grect();
        if (!v->visible() || !v->enabled() || !r || r.in(p)) continue;
        PointPositionValue ppV = getPointPosition(r.x0, r.y0, r.x1, r.y1, p.x, p.y, dc, false, true);
        if (ppV.pointPosition != ppNone)
        {
            v->correctPointPositionOut(ppV.pointPosition);
            if (isVisible(Vector2F(ppV.x, ppV.y), v))
            {
                PointPosition pp = ppV.pointPosition;
                if (pp != ppNone) return { pp, v };
            }
        }
    }
    for (int i = 0, c = eA.count(); i < c; i++)
    {
        View* v = dynamic_cast<View*>(eA.at(i));
        if (!v->visible()) continue;
        RectF r = v->grect() & client;
        if (r.in(p))
        {
            PointPositionResult res = v->pointPositionOutInternal(p, dc, r);
            if (res.object) return res;
            break;
        }
    }
    return { ppNone, nullptr };
}

PointPositionResult View::pointPositionInInternal(const Vector2F& p, float dc, const RectF& client, bool inClient) const
{
    RectF r = (inClient ? gclient() : grect()) & client;
    if (r.in(p) && enabled())
    {
        PointPositionValue ppV = getPointPosition(r.x0, r.y0, r.x1, r.y1, p.x, p.y, dc, true, false);
        PointPosition pp = ppV.pointPosition;
        correctPointPositionIn(pp);
        if (pp != ppNone) return { pp, const_cast<View*>(this) };
    
        LinkedArray eA = eventArray();
        RectF thisClient = client & gclient();
        for (int i = 0, c = eA.count(); i < c; i++)
        {
            View* v = dynamic_cast<View*>(eA.at(i));
            if (!v->visible() || !v->rect()) continue;
            RectF r = v->grect() & thisClient;
            if (r.in(p))
            {
                PointPositionResult ppR = v->pointPositionInInternal(p, dc, r, inClient);
                return ppR;
            }
        }
    }

    return { ppNone, nullptr };
}

void View::colorGrad(const RGBAColor& colorGrad, int dc)
{
    RGBAColor color = colorGrad;
    if (color.r < dc) color.r = dc; else if (color.r > 255 - dc) color.r = 255 - dc;
    if (color.g < dc) color.g = dc; else if (color.g > 255 - dc) color.g = 255 - dc;
    if (color.b < dc) color.b = dc; else if (color.b > 255 - dc) color.b = 255 - dc;
    _backgroundGradient[0] = color;
    _backgroundGradient[1] = RGBAColor(color.r - dc, color.g + dc, color.b + dc, color.a);
    _backgroundGradient[2] = RGBAColor(color.r + dc, color.g - dc, color.b + dc, color.a);
    _backgroundGradient[3] = RGBAColor(color.r + dc, color.g + dc, color.b - dc, color.a);
}

void View::drawShadow()
{
    if (_shadowIntensity <= 0.0f) return;
    RectF shadowRect(grect() + _shadowOffset);
    byte dark = (byte)(255 * (1.0f - _shadowIntensity));
    window.drawRect(shadowRect, RGBAColor(dark, dark, dark, 200));
}

void View::drawBackground()
{
    if (!withoutBackground())
    {
        if (showDisableGround() && !enabled()) window.drawRect(grect(), _disableGroundColor);
        else if (showActiveGround() && this == window.active()) window.drawRect(grect(), _activeGroundColor);
        else { if (showGradient()) window.drawRectGrad(grect(), _backgroundGradient); else window.drawRect(grect(), _color); }
    }
    if (_image) drawImage(_image, Vector2F(0, 0), _imageAlign, _alpha, _colorKey, _threshold);
}

void View::drawBorder()
{
    RectF r = grect();
    if (_borderStyle == bsConvex)
    {
        window.drawLine(r.x0, r.y0, r.x1, r.y0, _lightBorderColor);
        window.drawLine(r.x0, r.y0, r.x0, r.y1, _lightBorderColor);
        window.drawLine(r.x0, r.y1, r.x1, r.y1, _darkBorderColor);
        window.drawLine(r.x1, r.y0, r.x1, r.y1, _darkBorderColor);
    }
    else if (_borderStyle == bsConcave)
    {
        window.drawLine(r.x0, r.y0, r.x1, r.y0, _darkBorderColor);
        window.drawLine(r.x0, r.y0, r.x0, r.y1, _darkBorderColor);
        window.drawLine(r.x0, r.y1, r.x1, r.y1, _lightBorderColor);
        window.drawLine(r.x1, r.y0, r.x1, r.y1, _lightBorderColor);
    }
    else if (_borderStyle == bsFlat)
    {
        window.drawLine(r.x0, r.y0, r.x1, r.y0, _lightBorderColor);
        window.drawLine(r.x0, r.y0, r.x0, r.y1, _lightBorderColor);
        window.drawLine(r.x0, r.y1, r.x1, r.y1, _lightBorderColor);
        window.drawLine(r.x1, r.y0, r.x1, r.y1, _lightBorderColor);
    }
}

void View::draw(const RectF& parentClip)
{
    if (!parentClip) return;
    RectF r = grect();
    if (!r) return;
    RectF viewBounds = r;
    if (showShadow()) viewBounds |= r + _shadowOffset;
    RectF currentClip = parentClip & viewBounds;
    if (!currentClip) return;
    window.setScissor(currentClip);
    if (showShadow()) drawShadow();

    window.setScissor(r & parentClip);
    drawBackground();
    drawBorder();

    RectF c = gclient();
    if (!c) return;
    RectF childrenClip = currentClip & c;
    if (!childrenClip) return;
    window.setScissor(childrenClip);
    //if (!editView()) 
        drawText();
    drawBefore();

    LinkedArray dA = drawArray();
    for (int i = 0, c = dA.count(); i < c; i++)
    {
        View* v = (View*)dA.at(i);
        RectF currClip = v->clientRect() & parentClip;
        if (!currClip) continue;
        window.setScissor(currClip);
        if (v->visible()) v->draw(currClip);
    }

    window.setScissor(childrenClip);
    //if (editView()) drawText();
    drawAfter();
    //window.disableScissor();
}

void View::drawImage(ImageData* imageData, float x, float y, ImageAlign align, unsigned char alpha, RGBAColor colorKey, float threshold) const
{
    if (!imageData) return;
    if (!imageData->valid()) return;

    // Получаем текущее отсечение из window
    RectF currentScissor = window.scissorClip(); // Должен возвращать _scissorClip
    RectF clientArea = gclient();

    // Вычисляем новое отсечение как пересечение текущего и clientArea
    RectF newScissor = currentScissor ? currentScissor & clientArea : clientArea & window.rect();

    // Проверяем, есть ли область для рисования
    if (!newScissor) return;

    float imgWidth = static_cast<float>(imageData->width());
    float imgHeight = static_cast<float>(imageData->height());

    float drawX = x;
    float drawY = y;
    float drawWidth = imgWidth;
    float drawHeight = imgHeight;

    // Устанавливаем новое отсечение (setScissor сам проверит валидность)
    window.setScissor(newScissor);

    switch (align)
    {
    case iaRightTop:
        drawX = clientArea.x1 - imgWidth - x;
        break;

    case iaLeftBottom:
        drawY = clientArea.y1 - imgHeight - y;
        break;

    case iaRightBottom:
        drawX = clientArea.x1 - imgWidth - x;
        drawY = clientArea.y1 - imgHeight - y;
        break;

    case iaCenter:
        drawX = clientArea.x0 + (clientArea.w() - imgWidth) / 2.0f + x;
        drawY = clientArea.y0 + (clientArea.h() - imgHeight) / 2.0f + y;
        break;

    case iaLeftCenter:
        drawY = clientArea.y0 + (clientArea.h() - imgHeight) / 2.0f + y;
        break;

    case iaRightCenter:
        drawX = clientArea.x1 - imgWidth - x;
        drawY = clientArea.y0 + (clientArea.h() - imgHeight) / 2.0f + y;
        break;

    case iaCenterTop:
        drawX = clientArea.x0 + (clientArea.w() - imgWidth) / 2.0f + x;
        break;

    case iaCenterBottom:
        drawX = clientArea.x0 + (clientArea.w() - imgWidth) / 2.0f + x;
        drawY = clientArea.y0 + (clientArea.h() - imgHeight) / 2.0f + y;
        break;

    case iaScale:
    {
        float scaleX = clientArea.w() / imgWidth;
        float scaleY = clientArea.h() / imgHeight;
        float scale = std::min(scaleX, scaleY);

        drawWidth = imgWidth * scale;
        drawHeight = imgHeight * scale;

        // Округление координат для предотвращения размытия на границах пикселей
        drawX = std::floor(clientArea.x0 + (clientArea.w() - drawWidth) / 2.0f + x);
        drawY = std::floor(clientArea.y0 + (clientArea.h() - drawHeight) / 2.0f + y);
        break;
    }

    case iaClient:
    {
        drawWidth = clientArea.w();
        drawHeight = clientArea.h();
        drawX = clientArea.x0 + x;
        drawY = clientArea.y0 + y;
        break;
    }

    case iaMosaic:
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, imageData->textureId());

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        if (colorKey != 0)
        {
            glUseProgram(window.colorKeyShaderProgram());
            glUniform3f(window.colorKeyUniform(), colorKey.r, colorKey.g, colorKey.b);
            glUniform1f(window.thresholdUniform(), threshold);
        }

        glColor4ub(255, 255, 255, alpha);

        float repeatX = std::ceil(clientArea.w() / imgWidth);
        float repeatY = std::ceil(clientArea.h() / imgHeight);
        float texOffsetX = std::fmod(x, imgWidth) / imgWidth;
        float texOffsetY = std::fmod(y, imgHeight) / imgHeight;

        glBegin(GL_QUADS);
        glTexCoord2f(texOffsetX, texOffsetY);
        glVertex2f(clientArea.x0, clientArea.y0);

        glTexCoord2f(repeatX + texOffsetX, texOffsetY);
        glVertex2f(clientArea.x1, clientArea.y0);

        glTexCoord2f(repeatX + texOffsetX, repeatY + texOffsetY);
        glVertex2f(clientArea.x1, clientArea.y1);

        glTexCoord2f(texOffsetX, repeatY + texOffsetY);
        glVertex2f(clientArea.x0, clientArea.y1);
        glEnd();

        if (colorKey != 0)
            glUseProgram(0);

        glDisable(GL_TEXTURE_2D);

        window.setScissor(currentScissor);
        return;
    }

    case iaLeftTop:
    case iaNone:
    default:
        drawX = clientArea.x0 + x;
        drawY = clientArea.y0 + y;
        break;
    }

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, imageData->textureId());

    // Убеждаемся, что настройки фильтрации правильные для текущего рендера
    // (они уже установлены при загрузке, но на всякий случай обновляем)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (colorKey != 0)
    {
        glUseProgram(window.colorKeyShaderProgram());
        glUniform3f(window.colorKeyUniform(), colorKey.r, colorKey.g, colorKey.b);
        glUniform1f(window.thresholdUniform(), threshold);
    }

    glColor4ub(255, 255, 255, alpha);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(drawX, drawY);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(drawX + drawWidth, drawY);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(drawX + drawWidth, drawY + drawHeight);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(drawX, drawY + drawHeight);
    glEnd();

    if (colorKey != 0) glUseProgram(0);

    glDisable(GL_TEXTURE_2D);

    // Восстанавливаем отсечение
    window.setScissor(currentScissor);
}

View* View::main() const { return window.main(); }
Event& View::event() const { return window.event(); }

void GLWindow::draw()
{
    clear(_main->color());
    main()->draw();
}

void View::onOperProcessInternal()
{
    Event& e = event();
    RectF r = rect(), r0 = r, gr;
    Vector2F ms = minSize(), p;
    RectF rc;
    View* root = this->root();
    if (root)
    {
        RectF cl = root->client();
        rc.a = cl.a - root->rect().a;
        rc.b.x = rc.a.x + cl.w() - 1;
        rc.b.y = rc.a.x + cl.h() - 1;
    }
    else
    {
        rc.a = 0;
        rc.b.x = window.width();
        rc.b.y = window.height();
    }
    PointPosition pp = e.oper.pointPosition;
    switch (pp)
    {
    case ppLeft:
        r.a.x = e.mouseX - e.dCA.x;
        if (r.w() >= ms.x && r.a.x >= rc.a.x) rect(r);
        break;
    case ppRight:
        r.b.x = e.mouseX - e.dCB.x;
        if (r.w() >= ms.x && r.b.x <= rc.b.x) rect(r);
        break;
    case ppTop:
        r.a.y = e.mouseY - e.dCA.y;
        if (r.h() >= ms.y && r.a.y >= rc.a.y) rect(r);
        break;
    case ppBottom:
        r.b.y = e.mouseY - e.dCB.y;
        if (r.h() >= ms.y && r.b.y <= rc.b.y) rect(r);
        break;
    case ppLeftTop:
        r.a = Vector2F(e.mouseX, e.mouseY) - e.dCA;
        if (r.w() >= ms.x || r.h() >= ms.y)
        {
            if (r.w() < ms.x || r.a.x < rc.a.x) r.a.x = r0.a.x;
            else if (r.h() < ms.y || r.a.y < rc.a.y) r.a.y = r0.a.y;
            rect(r);
        }
        break;
    case ppRightTop:
        r.b.x = e.mouseX - e.dCB.x;
        r.a.y = e.mouseY - e.dCA.y;
        if (r.w() >= ms.x || r.h() >= ms.y)
        {
            if (r.w() < ms.x || r.b.x > rc.b.x) r.b.x = r0.b.x;
            else if (r.h() < ms.y || r.a.y < rc.a.y) r.a.y = r0.a.y;
            rect(r);
        }
        break;
    case ppRightBottom:
        r.b = Vector2F(e.mouseX, e.mouseY) - e.dCB;
        if (r.w() >= ms.x || r.h() >= ms.y)
        {
            if (r.w() < ms.x || r.b.x > rc.b.x) r.b.x = r0.b.x;
            else if (r.h() < ms.y || r.b.y > rc.b.y) r.b.y = r0.b.y;
            rect(r);
        }
        break;
    case ppLeftBottom:
        r.a.x = e.mouseX - e.dCA.x;
        r.b.y = e.mouseY - e.dCB.y;
        if (r.w() >= ms.x || r.h() >= ms.y)
        {
            if (r.w() < ms.x || r.a.x < rc.a.x) r.a.x = r0.a.x;
            else if (r.h() < ms.y || r.b.y > rc.b.y) r.b.y = r0.b.y;
            rect(r);
        }
        break;
    case ppMove:
        gr = grect();
        p = Vector2F(e.mouseX, e.mouseY);
        gr.a = p - e.dCA;
        gr.b = p - e.dCB;
        if (!(gr & main()->client())) gr = grect();
        grect(gr);
        changeRoot(pointIn(p, this, true), p);
        break;
    case ppSelect:
    {
        p = Vector2F(e.mouseX, e.mouseY);
        Vector2I pe = position(p);
        selEnd(pe);
        if (!multiLine())
        {
            int l = lcount(0);
            selEnd(Vector2I(pe.x > l ? l : pe.x, 0));
        }
        e.handled = true;
    }
    }
    if (pp != ppSelect && pp != ppMove)
    {
        View* r = this->root();
        if (r &&  r->container())
        {
            int i = index();
            View* prev = nullptr;
            int j = i - 1;
            while (j > 0)
            {
                View* v = r->at(j);
                if ((v->visible() || v->alignUnvisible()) && !v->disableAlign())
                {
                    prev = v;
                    break;
                }
                j--;
            }
            View* next = nullptr;
            j = i + 1;
            while (j < r->_count)
            {
                View* v = r->at(j);
                if ((v->visible() || v->alignUnvisible()) && !v->disableAlign())
                {
                    next = v;
                    break;
                }
                j++;
            }
            if (r->alignHoriz())
            {
                if (prev) prev->_rect.b.x = _rect.a.x - r->interval() - 1;
                if (next) next->_rect.a.x = _rect.b.x + r->interval() + 1;
            }
            else
            {
                if (prev) prev->_rect.b.y = _rect.a.y - r->interval() - 1;
                if (next) next->_rect.a.y = _rect.b.y + r->interval() + 1;
            }
            r->reAlign();
        }
    }
}

void View::onOperTickInternal()
{
    Event& e = event();
    if (e.oper.pointPosition == ppSelect && e.operTick % 10 == 0 && !disableSelect())
    {
        Vector2F p(e.mouseX, e.mouseY);
        if (!grect().in(p))
        {
            float l = lineHeight();
            Vector2F s(l);
            float dx = 0, dy = 0;
            float x = p.x, y = p.y, h = s.y + interval();
            RectF r = gclient();
            if (p.y < r.a.y)
            {
                if (multiLine()) dy = h;
                y = r.a.y;
            }
            else if (p.y + h - 1 > r.b.y)
            {
                if (multiLine())
                {
                    dy = -h;
                    y = r.b.y - h;
                }
                else y = r.a.y;
            }
            if (p.x < r.a.x)
            {
                dx = s.x;
                x = r.a.x;
            }
            else if (p.x + s.x - 1 > r.b.x)
            {
                dx = -s.x;
                x = r.b.x - s.x;
            }

            if (dx <= 0 || dy <= 0)
            {
                if (dx > 0) dx = 0;
                if (dy > 0) dy = 0;
                Vector2F p = parall(), n = Vector2F(p.x + dx, p.y + dy);
                parall(n);
                Vector2I pp = position(Vector2F(x, y));
                selEnd(pp);
                scrollTo();
            }
        }
    }
}

void View::onMouseLeftPressedInternal()
{
    Event& e = event();
    if (editView() && inEdit())
    {
        Vector2I v = position(Vector2F(e.mouseX, e.mouseY));
        selEnd(v);
        if (!multiLine())
        {
            Lines* l = lines();
            ustring* s = l && l->count() > 0 ? l->at(0) : &sEmpty;
            selEnd(Vector2I(std::min(v.x, s->count()), 0));
        }
        selStart(selEnd());
    }
    e.handled = true;
}

void View::onEnterInternal()
{
    if (editView())
    {
        if (!multiLine())
        {
            parall(0);
            selEnd(Z_V2I);
            selStart(selEnd());
        }
        if (cellMode()) inEdit(false); else inEdit(true);
        if (hasText() && inEdit() && !multiLine() && lcount()) selEnd(Vector2I(lcount(0), 0));
        scrollTo();
        event().handled = true;
    }
}

void View::onLeaveInternal()
{
    if (editView())
    {
        if (!multiLine())
        {
            parall(0);
            selEnd(Z_V2I);
            selStart(selEnd());
        }
        if (_value) _value->validate();
    }
}

int View::activeIndex()
{
    int c = count();
    for (int i = 0; i < c; i++) if (at(i)->active()) return i;
    return c ? 0 : -1;
}

void View::scrollTo()
{
    RectF r = gclient();
    if (!r) return;
    RectF rr = positionRect(selEnd());
    float dx = 0, dy = 0;
    if (rr.b.x > r.b.x) dx = r.b.x - rr.b.x;
    else if (rr.a.x < r.a.x) dx = r.a.x - rr.a.x;
    if (rr.b.y > r.b.y && multiLine()) dy = r.b.y - rr.b.y;
    else if (rr.a.y < r.a.y && multiLine()) dy = r.a.y - rr.a.y;
    if (dx != 0 || dy != 0) parall(parall() + Vector2F(dx, dy));
}

bool View::activeNext(int dc, bool correct, bool dir, bool circle)
{
    int idx = activeIndex();
    if (dc <= 0) return idx >= 0;
    if (idx < 0) return false;
    int di = dir ? 1 : -1;
    idx += di;
    View* v = nullptr;
    while (idx >= 0 && idx < count())
    {
        v = at(idx);
        if (v && v->canActive())
        {
            dc--;
            if (dc <= 0) break;
        }
        idx += di;
    }
    if (!v && circle)
    {
        idx = dir ? 0 : count() - 1;
        while (idx >= 0 && idx < count())
        {
            v = at(idx);
            if (v && v->canActive())
            {
                dc--;
                if (dc <= 0) break;
            }
            idx += di;
        }
    }
    if (v && dc <= 0)
    {
        v->active(true, correct, dir);
        return true;
    }
    return false;
}

Uint32 View::getCurr(int dx, int dy)
{
    Vector2I p = selEnd();
    dy += p.y;
    Lines* l = lines();
    if (dy >= 0 && dy < l->count())
    {
        dx += p.x;
        if (dx >= 0 && dx < l->at(dy)->count()) return l->at(dy)->at(dx);
    }
    return 0;
}

Vector2I View::addStrRowLR(Vector2I a, int d)
{
    bool ml = multiLine();
    if (ml && d > 0) return { std::max(0, a.x + d), a.y };
    if (!d) return a;
    Vector2I res;
    int lc = lcount();
    if (!ml && lc > 1) lc = 1;
    if (a.y < 0 || a.y >= lc) return a;
    int sc = lines()->at(a.y)->count();
    if (a.x < 0 || (!ml && a.x > sc)) return a;
    res.y = a.y;
    res.x = a.x;
    if (d > 0)
    {
        for (int i = a.x; i < a.x + d; i++)
        {
            if (i >= sc)
            {
                if (res.y + 1 < lc)
                {
                    res.x = 0;
                    res.y++;
                    sc = lines()->at(res.y)->count();
                }
                else return res;
            }
            else res.x++;
        }
    }
    else
    {
        for (int i = a.x; i > a.x + d; i--)
        {
            if (i <= 0)
            {
                if (res.y > 0)
                {
                    res.y--;
                    sc = lines()->at(res.y)->count();
                    res.x = sc;
                }
                else return res;
            }
            else res.x--;
        }
    }

    return res;
}

bool View::addSelEndLR(int row)
{
    Vector2I p = selEnd();
    selEnd(addStrRowLR(selEnd(), row));
    return p != selEnd();
}

Vector2I View::addStrRowUD(Vector2I a, int d)
{
    if (a.x < 0 || a.y < 0) return { std::max(0, a.x), std::max(0, a.y) };
    return { std::max(0, a.x), std::max(0, a.y + d) };
}

bool View::addSelEndUD(int str)
{
    Vector2I p = selEnd();
    selEnd(addStrRowUD(selEnd(), str));
    return p != selEnd();
}

void View::leftKey()
{
    Event& d = event();
    bool res;
    if (window.control())
    {
        Uint32 ch = 0;
        while (addSelEndLR(-1) && (ch = getCurr(-1)) <= chSpace && ch);
        while (addSelEndLR(-1) && (ch = getCurr(-1)) > chSpace && ch);
        res = true;
    }
    else res = addSelEndLR(-1);
    d.handled = true;
    if (res) checkSel();
}

void View::rightKey()
{
    Event& d = event();
    bool res;
    if (window.control())
    {
        Uint32 ch = 0;
        while (addSelEndLR(1) && (ch = getCurr()) <= chSpace && ch);
        while (addSelEndLR(1) && (ch = getCurr()) > chSpace && ch);
        res = true;
    }
    else res = addSelEndLR(1);
    d.handled = true;
    if (res) checkSel();
}

void View::upKey()
{
    Event& d = event();
    bool res = addSelEndUD(-1);
    if (res) checkSel();
    d.handled = true;
}

void View::downKey()
{
    Event& d = event();
    bool res = addSelEndUD(1);
    if (res) checkSel();
    d.handled = true;
}

void View::pageUpKey()
{
    Event& d = event();
    bool res = addSelEndUD((int)(-rect().h() / (lineHeight() + interval()) - 1));
    if (res) checkSel();
    d.handled = true;
}

void View::pageDownKey()
{
    Event& d = event();
    bool res = addSelEndUD((int)(rect().h() / (lineHeight() + interval()) - 1));
    if (res) checkSel();
    d.handled = true;
}

void View::homeKey()
{
    Event& d = event();
    selEnd(window.control() ? Z_V2I : Vector2I(0, selEnd().y));
    checkSel();
    d.handled = true;
}

void View::endKey()
{
    Event& d = event();
    int lc = lines()->count();
    if (!multiLine() && lc > 1) lc = 1;
    if (window.control()) selEnd(Vector2I(selEnd().x, lc > 0 ? lc - 1 : 0));
    int y = selEnd().y;
    selEnd(Vector2I(y >= 0 && y < lc ? lines()->at(y)->count() : 0, y));
    checkSel();
    d.handled = true;
}

void View::delSelected()
{
    if (isSelected())
    {
        selEnd(lines()->blockRemove(selStart(), selEnd(), squareSel(), canChangeComposition()));
        clearSel();
    }
}

void View::blockSet(ustring text, Vector2I from)
{
    if (isSelected()) delSelected();
    Vector2I pos = lines()->blockSet(text, from, squareSel(), canChangeComposition());
    selStart(pos);
    selEnd(pos);
}

void View::fromClipboard()
{
    string text;
    clip::get_text(text);
    blockSet(ustring(text), selEnd());
}

void View::toClipboard()
{
    if (isSelected())
    {
        ustring s32 = lines()->blockGet(selStart(), selEnd(), squareSel());
        clip::set_text(s32.utf8());
    }
}

void View::cKey()
{
    if (window.control())
    {
        Event& d = event();
        toClipboard();
        d.handled = true;
    }
}

void View::vKey()
{
    if (window.control() && !readOnly() && inEdit())
    {
        Event& d = event();
        lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
        fromClipboard();
        d.handled = true;
        lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
    }
    else charKey();
}

void View::insKey()
{
    Event& d = event();
    if (window.control())
    {
        toClipboard();
        d.handled = true;
    }
    else if (window.shift() && !readOnly() && inEdit())
    {
        lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
        fromClipboard();
        d.handled = true;
        lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
    }
    else
    {
        insertMode(!insertMode());
        d.handled = true;
    }
}

void View::zKey()
{
    if (window.control() && !readOnly() && inEdit())
    {
        Event& d = event();
        Vector2I ss, se;
        bool square, insMode;
        if (lines()->histRestore(ss, se, square, insMode, 1))
        {
            squareSel(square);
            insertMode(insMode);
            selStart(ss);
            selEnd(se);
        }
    }
}

void View::yKey()
{
    Event& d = event();
    if (window.control() && !readOnly() && inEdit())
    {
        Vector2I ss, se;
        bool square, insMode;
        if (lines()->histRestore(ss, se, square, insMode, -1))
        {
            squareSel(square);
            insertMode(insMode);
            selStart(ss);
            selEnd(se);
        }
    }
}

void View::tabKey()
{
    if (!readOnly() && inEdit() && multiLine() && !window.control())
    {
        Event& d = event();
        lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
        delSelected();
        lines()->strChar(selEnd(), sTab, insertMode(), canChangeComposition());
        addSelEndLR(sTab.count());
        selStart(selEnd());
        lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
        d.handled = true;
    }
}

void View::invertBoolData()
{
    if (inEdit() && !readOnly())
    {
        Event& d = event();
        DataTag* dt = value();
        Lines* l = dt->lines();
        ustring* value = l->count() ? l->at(0) : nullptr;
        if (value && *value == *dt->vTrue()) l->at(0, new ustring(*dt->vFalse())); else l->at(0, new ustring(*dt->vTrue()));
        selStart(Z_V2I);
        selEnd(Z_V2I);
        d.handled = true;
    }
}

void View::kKey()
{
    if (window.control())
    {
        Event& d = event();
        lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
        squareSel(!squareSel());
        lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
        d.handled = true;
    }
    else charKey();
}

void View::delKey()
{
    if (!readOnly() && inEdit())
    {
        Event& d = event();
        lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
        if (isSelected()) delSelected(); else lines()->strJoin(selEnd(), canChangeComposition());
        lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
        d.handled = true;
    }
}

void View::enterKey()
{
    if (!readOnly() && inEdit())
    {
        if (multiLine() && canChangeComposition())
        {
            Event& d = event();
            lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
            clearSel();
            lines()->strSplit(selEnd());
            selEnd(Vector2I(0, selEnd().y + 1));
            selStart(selEnd());
            lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
            d.handled = true;
        }
        if (!multiLine())
        {
            if (_value) _value->validate();
            selEnd(Z_V2I);
            selStart(Z_V2I);
            if (cellMode())
            {
                Event& d = event();
                inEdit(false);
                d.handled = true;
            }
        }
    }
}

bool View::activeNextString(int dc, bool correct, bool dir, bool circle)
{
    if (dc <= 0) return active();
    View* r, *r2;
    r = root();
    r2 = r->root();
    if (r2 && r2->table())
    {
        int idx1 = r->find(this);
        int idx2 = r2->find(r);
        if (idx1 >= 0 && idx2 >= 0)
        {
            int di = dir ? 1 : -1, c = r2->count(), i = idx2 + dir;
            View* v, *vv;
            while (i >= 0 && i < c)
            {
                vv = r2->at(i);
                if (vv->canActive() && vv->container()) dc--;
                if (dc <= 0)
                {
                    v = vv->at(idx1);
                    if (v->canActive())
                    {
                        v->active(true, correct, dir);
                        return true;
                    }
                }
                i += di;
            }
            if (circle)
            {
                i = dir ? 0 : c;
                while (i >= 0 && i < c)
                {
                    vv = r2->at(i);
                    if (vv->canActive() && vv->container()) dc--;
                    if (dc <= 0)
                    {
                        v = vv->at(idx1);
                        if (v->canActive())
                        {
                            v->active(true, correct, dir);
                            return true;
                        }
                    }
                    i += di;
                }
            }
        }
    }
    return false;
}

void View::onKeyPressedInternal()
{
    Event& e = event();
    if (editView())
    {
        //active(this);
        if (inEdit())
        {
            lines();
            if (value()->type() != deBool)
                switch (e.key)
                {
                case GLFW_KEY_LEFT:
                    leftKey();
                    break;
                case GLFW_KEY_RIGHT:
                    rightKey();
                    break;
                case GLFW_KEY_UP:
                    upKey();
                    break;
                case GLFW_KEY_DOWN:
                    downKey();
                    break;
                case GLFW_KEY_HOME:
                    homeKey();
                    break;
                case GLFW_KEY_END:
                    endKey();
                    break;
                case GLFW_KEY_PAGE_UP:
                    pageUpKey();
                    break;
                case GLFW_KEY_PAGE_DOWN:
                    pageDownKey();
                    break;
                case GLFW_KEY_INSERT:
                    insKey();
                    break;
                case GLFW_KEY_DELETE:
                    delKey();
                    break;
                case GLFW_KEY_TAB:
                    tabKey();
                    break;
                case GLFW_KEY_ENTER:
                    enterKey();
                    break;
                case GLFW_KEY_C:
                    cKey();
                    break;
                case GLFW_KEY_V:
                    vKey();
                    break;
                case GLFW_KEY_Y:
                    yKey();
                    break;
                case GLFW_KEY_Z:
                    zKey();
                    break;
                case GLFW_KEY_K:
                    kKey();
                    break;
                case GLFW_KEY_BACKSPACE:
                    backSpaceKey();
                    break;
                }
            scrollTo();
        }
        else if (e.key == GLFW_KEY_ENTER && cellMode() && !multiLine())
        {
            inEdit(true);
            int sc = lcount(0);
            parall(Z_V2F);
            selStart(Z_V2I);
            selEnd(Vector2I(sc, 0));
            e.handled = true;
        }
    }
    if (!e.handled)
    {
        View* r;

        if (e.key == GLFW_KEY_TAB)
        {
            r = root();
            e.handled = r ? r->activeNext(1, true, !window.shift()) : false;
            if (e.handled) return;
        }

        switch (e.key)
        {
        case GLFW_KEY_RIGHT:
            r = root();
            if (r)
            {
                if (!r->container() || r->container() && r->alignHoriz()) e.handled = r->activeNext(1, true, true, r->activeCircle());
                else { View* r2 = r->root(); e.handled = r2 ? activeNextString(1, true, true, r2->activeCircle()) : false; }
            }
            break;
        case GLFW_KEY_LEFT:
            r = root();
            if (r)
            {
                if (!r->container() || r->container() && r->alignHoriz()) e.handled = r->activeNext(1, true, false, r->activeCircle());
                else { View* r2 = r->root(); e.handled = r2 ? activeNextString(1, true, true, r2->activeCircle()) : false; }
            }
            break;
        case GLFW_KEY_DOWN:
            r = root();
            if (r)
            {
                if (!r->container() || r->container() && !r->alignHoriz()) e.handled = r->activeNext(1, true, true, r->activeCircle());
                else { View* r2 = r->root(); e.handled = r2 ? activeNextString(1, true, true, r2->activeCircle()) : false; }
            }
            break;
        case GLFW_KEY_UP:
            r = root();
            if (r)
            {
                if (!r->container() || r->container() && !r->alignHoriz()) e.handled = r->activeNext(1, true, false, r->activeCircle());
                else { View* r2 = r->root(); e.handled = r2 ? activeNextString(1, true, true, r2->activeCircle()) : false; }
            }
            break;
        }
    }
}

void View::backSpaceKey()
{
    if (inEdit() && !readOnly())
    {
        if (isSelected())
        {
            Event& d = event();
            lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
            delSelected();
            d.handled = true;
            lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
            changed();
        }
        else if (addSelEndLR(-1))
        {
            Event& d = event();
            lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
            selStart(selEnd());
            lines()->strJoin(selEnd(), canChangeComposition());
            lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
            d.handled = true;
        }
    }
}

void View::charKey()
{
    Event& d = event();
    if (!readOnly() && inEdit() && !(d.character == 32 && _value && _value->type() == deBool))
    {
        lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
        delSelected();
        ustring s = &d.character;
        lines()->strChar(selEnd(), s, insertMode(), canChangeComposition());
        addSelEndLR(1);
        selStart(selEnd());
        lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
        d.handled = true;
    }
}

void View::onCharInputInternal()
{
    if (inEdit() && !readOnly())
    {
        Event& d = event();
        if (_value && _value->type() != deBool)
        {
            if (d.character == 8)
            {
            }
            else if (d.character == 13 && multiLine())
            {
            }
            else if (d.character >= chSpace)
            {
                charKey();
            }
            scrollTo();
        }
        else if (d.character == 32) invertBoolData();
    }
}

void View::onMouseScrollInternal()
{
    if (!window.keyStates(GLFW_KEY_LEFT_SHIFT) && !window.keyStates(GLFW_KEY_RIGHT_SHIFT) && !disableParallY() && !disableServiceB())
    {
        RectF a = area();
        Event& e = event();
        float y0 = 0, y1 = -a.h() + 1, dy = (y1 - y0) / 100;
        float s = e.scrollY > 0 ? -1.0f : 1.0f;
        float y = parallY() + s * dy;
        if (y < y1) y = y1; else if (y > y0) y = y0;
        if (y != parallY()) parallY(round(y));
        e.handled = true;
    }
    else if ((window.keyStates(GLFW_KEY_LEFT_SHIFT) || window.keyStates(GLFW_KEY_RIGHT_SHIFT)) && !disableServiceR())
    {
        RectF a = area();
        Event& e = event();
        float x0 = 0, x1 = -a.w() + 1, dx = (x1 - x0) / 100;
        float s = e.scrollY > 0 ? -1.0f : 1.0f;
        float x = parallX() + s * dx;
        if (x < x1) x = x1; else if (x > x0) x = x0;
        if (x != parallX()) parallX(round(x));
        e.handled = true;
    }
}

bool GLWindow::mouseChange()
{
    View* v = _main->pointIn(Vector2F(_event.mouseX, _event.mouseY), nullptr, false);
    if (_event.mouseObject != v)
    {
        if (_event.mouseObject) _event.mouseObject->onMouseLeave();
        _event.mouseObject = v;
        if (v) v->onMouseEnter();
        return true;
    }
    return false;
}

void GLWindow::onTick(View* v)
{
    if (!v) v = _main;
    if (v == _main && _event.oper.pointPosition != ppNone && _event.oper.object)
    {
        _event.oper.object->onOperTick();
    }
    LinkedArray la = v->eventArray();
    for (int i = 0, c = la.count(); i < c; i++)
    {
        View* v = (View*)la.at(i);
        onTick(v);
    }
    v->onTick();
}

bool inView(View* container, View* v)
{
    if (!container) return false;
    View* root = v;
    while (root)
    {
        if (root == container) return true;
        root = root->root();
    }
    return false;
}

bool inItem(View* container, View* v)
{
    if (!container || !v) return false;
    if (container->item() == v || container == v) return true;
    for (int i = 0, c = container->count(); i < c; i++)
    {
        View* cont = container->at(i);
        if (inItem(cont, v)) return true;
        if (inItem(cont->item(), v)) return true;
    }
    return false;
}

void View::beforeRemove()
{
    View* root = this->root();
    if (inView(this, window.prevActive())) window.prevActive(nullptr);
    bool wasActive = false;
    if (inView(this, window.active())) { window.active(root); wasActive = true; }
    Event& e = event();
    if (inView(this, e.mouseObject)) e.mouseObject = root;
    if (inView(this, e.oper.object)) { e.oper.object = nullptr; e.oper.pointPosition = ppNone; }
    onLeave();
    onMouseLeave();
    if (root) root->onMouseEnter();
}

void View::setInvisibleTempWindows(View* exclude) const
{
    for (int i = count() - 1; i >= 0; i--)
    {
        View* r = at(i);
        r->setInvisibleTempWindows(exclude);
        if (r->tempWindow() && !inItem(r, exclude))
        {
            r->beforeRemove();
            r->visible(false);
        }
    }
}

bool GLWindow::pollEvent()
{
    bool res = translateEvent();
    if (!res) return false;
    _event.handled = false;
    {
        PointPosition pp = _event.oper.pointPosition;
        if (pp == ppSelect || pp == ppMove || pp == ppLeft || pp == ppTop || pp == ppRight || pp == ppBottom ||
            pp == ppLeftTop || pp == ppRightTop || pp == ppRightBottom || pp == ppLeftBottom)
        {
            if (_event.type == EventType::MouseReleased && _event.mouseButton == _event.operButton)
            {
                View* service = _event.oper.object->getService();
                View* v = service ? service : _event.oper.object;
                v->onOperEnd();
                PointPositionResult ppR = main()->pointPositionOut(Vector2F(_event.mouseX, _event.mouseY));
                cursor(ppR.pointPosition);
                _event.oper = ppR;
                _event.oper.pointPosition = ppNone;
                _event.operTick = 0;
                View* r = v->root();
                if (r && r->container())
                {
                    bool oldShrink = r->alignMin();
                    if (r->alignHoriz()) r->alignMin(v->rect().h() < _event.oldRect.h());
                    else r->alignMin(v->rect().w() < _event.oldRect.w());
                    r->diralignMin(oldShrink);
                }
                mouseChange();
                _event.oper.object = nullptr;
                return res;
            }
            if (_event.type == EventType::MouseMoved)
            {
                _event.oper.object->onOperProcess();
                _event.type = EventType::None;
            }
            return res;
        }
    }

    mouseChange();

    PointPositionResult ppR = main()->pointPositionOut(Vector2F(_event.mouseX, _event.mouseY));
    cursor(ppR.pointPosition);

    if (res && ppR.pointPosition != ppNone && ppR.object && _event.type == EventType::MousePressed && _event.mouseButton == GLFW_MOUSE_BUTTON_LEFT)
    {
        _event.oper = ppR;
        _event.p = Vector2F(_event.mouseX, _event.mouseY);
        _event.dCA = _event.p - ppR.object->rect().a;
        _event.dCB = _event.p - ppR.object->rect().b;
        _event.operButton = _event.mouseButton;
        _event.oldRect = ppR.object->rect();
        ppR.object->active(true);
        ppR.object->onOperBegin();
        return res;
    }

    ppR = main()->pointPositionIn(Vector2F(_event.mouseX, _event.mouseY));

    if (!isService() &&
        ppR.object && (
            ppR.pointPosition == ppServiceLeft && !ppR.object->disableServiceL() ||
            ppR.pointPosition == ppServiceTop && !ppR.object->disableServiceT() ||
            ppR.pointPosition == ppServiceRight && !ppR.object->disableServiceR() ||
            ppR.pointPosition == ppServiceBottom && !ppR.object->disableServiceB()))
    {
        bool b = isService();
        _event.oper = ppR;
        ppR.object->onService();
        View* s = ppR.object->getService();
        Vector2F p(_event.mouseX, _event.mouseY);
        if (s)
        {
            if (s->grect().in(p))
            {
                isService(true);
                mouseChange();
            }
            else ppR.object->remove(s);
        }
        return res;
    }

    View *object = main()->pointIn(Vector2F(_event.mouseX, _event.mouseY), nullptr, false);
    if (res && object && object->service() && _event.type == EventType::MouseMoved)
    {
        ppR.object = object;
        ppR.pointPosition = ppMove;
    }

    if (res && ppR.pointPosition == ppMove && ppR.object && _event.type == EventType::MouseMoved)
    {
        if (mouseButtons(GLFW_MOUSE_BUTTON_LEFT) && !ppR.object->disableSelect()) ppR.pointPosition = ppSelect;
        else if (!mouseButtons(GLFW_MOUSE_BUTTON_RIGHT) || ppR.object->disableMove()) ppR.pointPosition = ppNone;
        if (ppR.pointPosition != ppNone)
        {
            _event.oper = ppR;
            _event.p = Vector2F(_event.mouseX, _event.mouseY);
            if (ppR.pointPosition == ppMove)
            {
                _event.dCA = _event.p - ppR.object->grect().a;
                _event.dCB = _event.p - ppR.object->grect().b;
                _event.oldRect = ppR.object->grect();
            }
            else
            {
                _event.dCA = _event.p - ppR.object->rect().a;
                _event.dCB = _event.p - ppR.object->rect().b;
                _event.oldRect = ppR.object->rect();
            }
            _event.operButton = _event.mouseButton;
            _event.operTick = 0;
            ppR.object->active(true);
            ppR.object->onOperBegin();
            cursor(ppR.pointPosition);
            return res;
        }
    }

    ppR.object = object;

    if (res && _event.type == EventType::MouseDoubleClicked && ppR.object)
    {
        View* r = ppR.object;
        r->active(true);
        while (r && !_event.handled)
        {
            if (r->visible() && r->rect() && r->enabled()) r->onMouseDoubleClick();
            r = r->root();
        }
        return res;
    }

    if (res && _event.type == EventType::MousePressed && ppR.object)
    {
        View* r = ppR.object, *x = nullptr;
        if (!r->service()) main()->setInvisibleTempWindows(r);
        View* v0 = active();
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_LEFT)
        {
            while (r && !_event.handled)
            {
                if (r->visible() && r->rect() && r->enabled())
                {
                    r->onMouseLeftPressed();
                    if (_event.handled) x = r;
                }
                r = r->root();
            }
            View* v1 = active();
            if (x && v1 == v0) x->active(true);
            return res;
        }
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_RIGHT)
        {
            while (r && !_event.handled)
            {
                if (r->visible() && r->rect() && r->enabled())
                {
                    r->onMouseRightPressed();
                    if (_event.handled) x = r;
                }
                r = r->root();
            }
            View* v1 = active();
            if (x && v1 == v0) x->active(true);
            return res;
        }
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_MIDDLE)
        {
            while (r && !_event.handled)
            {
                if (r->visible() && r->rect() && r->enabled())
                {
                    r->onMouseMiddlePressed();
                    if (_event.handled) x = r;
                }
                r = r->root();
            }
            View* v1 = active();
            if (x && v1 == v0) x->active(true);
            return res;
        }
    }

    if (res && _event.type == EventType::MouseReleased && ppR.object)
    {
        View* r = ppR.object;
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_LEFT)
        {
            while (r && !_event.handled)
            {
                if (r->visible() && r->rect() && r->enabled()) r->onMouseLeftReleased();
                r = r->root();
            }
            return res;
        }
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_RIGHT)
        {
            while (r && !_event.handled)
            {
                if (r->visible() && r->rect() && r->enabled()) r->onMouseRightReleased();
                r = r->root();
            }
            return res;
        }
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_MIDDLE)
        {
            while (r && !_event.handled)
            {
                if (r->visible() && r->rect() && r->enabled()) r->onMouseMiddleReleased();
                r = r->root();
            }
            return res;
        }
    }

    if (res && _event.type == EventType::MouseMoved && ppR.object)
    {
        View* r = ppR.object;
        while (r && !_event.handled)
        {
            if (r->visible() && r->rect() && r->enabled()) 
                r->onMouseMove();
            r = r->root();
        }
        return res;
    }

    if (res && _event.type == EventType::MouseScrolled && ppR.object)
    {
        View* r = ppR.object;
        while (r && !_event.handled)
        {
            if (r->visible() && r->rect() && r->enabled()) r->onMouseScroll();
            r = r->root();
        }
        return res;
    }

    if (res && _event.type == EventType::KeyPressed && active())
    {
        View* r = active();
        while (r && !_event.handled)
        {
            r->onKeyPressed();
            r = r->root();
        }
        return res;
    }

    if (res && _event.type == EventType::KeyReleased && active())
    {
        View* r = active();
        while (r && !_event.handled)
        {
            r->onKeyReleased();
            r = r->root();
        }
        return res;
    }

    if (res && _event.type == EventType::CharInput && active())
    {
        View* r = active();
        if (r) r->correctViewHieractly();
        while (r && !_event.handled)
        {
            r->onCharInput();
            if (_event.handled) r->correctViewHieractly();
            r = r->root();
        }
        return res;
    }

    return res;
}

void View::checkSel() { if (!window.shift() || disableSelect()) clearSel(); }
float View::lineHeight() const { return tr.lineHeight(*_fontName, _fontSize, _fontStyle); }
Vector2F View::position(Vector2I pos) const { return positionRect(pos).a; }
Vector2F View::positionEnd(Vector2I pos) const { return positionRect(pos).b; }

void View::drawText()
{
    if (editView())
    {
        float h = lineHeight();
        float interval = this->interval();
        h += interval;
        Lines* l = _value && _value->_lines ? _value->_lines : nullptr;
        int lc = l ? l->count() : 0;
        if (lc)
        {
            Vector2I ss = selStart(), se = selEnd();
            RectF cc = client() - rect().a;
            if (!multiLine()) lc = 1;
            float maxh = h * lc - interval;
            RectF c = gclient();
            float y0 = c.a.y, x0 = c.a.x, xx;
            if (_vAlign == alBottom) y0 = c.b.y - maxh;
            else if (_vAlign == alCenter) y0 = round((c.a.y + c.b.y - maxh) / 2);
            y0 += parallY();
            float px = parallX();
            int i0 = (int)((c.a.y - y0) / h), i1 = (int)((c.b.y - y0 + h) / h);
            i0 = std::max(i0, 0);
            int i2 = std::min(lc - 1, i1);
            y0 += h * i0;
            bool cy = se.y >= 0 && se.y < lc;
            if (!disableHActiveLines() && (!limitHActiveLines() || cy))
            {
                RectF rr = positionRect(Vector2I(0, se.y));
                rr.x0 = -999999;
                rr.x1 = 999999;
                rr &= c;
                if (rr) window.drawRect(rr, activeGroundColor());
            }
            int maxl = 0;
            if (limitVActiveLines())
            {
                for (int i = i0; i <= i2; i++)
                {
                    ustring* s = l->at(i);
                    maxl = std::max(maxl, s->count());
                }
            }
            for (int i = i0; i <= i2; i++)
            {
                xx = x0 + px;
                ustring* s = l->at(i);
                if (!disableVActiveLines() && (!limitVActiveLines() || se.x >= 0 && se.x < maxl))
                {
                    RectF rr = positionRect(Vector2I(se.x, i)) & c;
                    if (rr) window.drawRect(rr, activeGroundColor());
                }
                if (_hAlign == alRight)
                {
                    RectF rr = tr.textRect(*s, 0, 0, *_fontName, _fontSize, _fontStyle);
                    x0 = c.b.x - rr.w() + 1;
                }
                else if (_hAlign == alCenter)
                {
                    RectF rr = tr.textRect(*s, 0, 0, *_fontName, _fontSize, _fontStyle);
                    x0 = round((c.a.x + c.b.x - rr.w() + 1) / 2);
                }
                if (highlighting())
                {
                    globalEditScaner.text(s);
                    globalEditScaner.scan();
                    float x = x0 + px;
                    for (int j = 0, c = s->count(); j < c; j++)
                    {
                        LexType lt = globalEditScaner.lexemTypeAtPos(j);
                        const RGBAColor* currColor;
                        switch (lt)
                        {
                        case ltComment:
                            currColor = &_commentColor;
                            break;
                        case ltIdent:
                        {
                            Uint32 ch = s->at(j);
                            if (ch >= L'а' && ch <= L'я' || ch >= L'А' && ch <= L'Я' || ch == L'ё' || ch == L'Ё') currColor = &_rusIdentColor;
                            else currColor = &_identColor;
                            break;
                        }
                        case ltNumber:
                            currColor = &_numberColor;
                            break;
                        case ltOper:
                            currColor = &_operColor;
                            break;
                        case ltString:
                            currColor = &_stringColor;
                            break;
                        default:
                            currColor = &_unknownColor;
                            break;
                        };
                        x = tr.drawChar(s->at(j), x, y0, *_fontName, _fontSize, *currColor, _fontStyle);
                        xx = x + 1;
                    }
                }
                else xx = tr.drawText(*s, x0 + px, y0, *_fontName, _fontSize, _fontColor, _fontStyle, ERectF) + 1;
                if (!disableEOLn())
                {
                    RectF rr(xx, y0, xx + 1, y0 + h - 1);
                    rr &= c;
                    if (rr) window.drawRect(xx, y0, xx + 4, y0 + h - 1, EOLnColor());
                }
                y0 += h;
            }
            if (!disableVActiveLines() && (!limitVActiveLines() || se.x >= 0 && se.x < maxl))
            {
                for (int i = i2 + 1; i <= i1; i++)
                {
                    RectF rr = positionRect(Vector2I(se.x, i)) & c;
                    if (rr) window.drawRect(rr, activeGroundColor());
                }
            }

            bool sel = isSelected();
            if (sel)
            {
                if (isInvSelected()) xchg(ss, se);
                if (squareSel() && ss.x > se.x) xchg(ss.x, se.x);
                se.x--;

                RectF rs;
                if (squareSel() || se.y == ss.y)
                {
                    for (int i = ss.y; i <= se.y; i++)
                    {
                        rs = RectF(position(Vector2I(ss.x, i)), positionEnd(Vector2I(se.x, i))) & c;
                        if (rs) window.drawInvertRect(rs);
                    }
                }
                else
                {
                    int x0, x1;
                    int lc = _value && _value->_lines ? _value->_lines->count() : 0;
                    Lines* lines = _value && _value->_lines ? _value->_lines : nullptr;
                    i0 = std::max(ss.y, i0);
                    i1 = std::min(se.y, i1);
                    for (int i = i0; i <= i1; i++)
                    {
                        int l = i >= 0 && i < lc ? lines->at(i)->count() - 1 : 0;
                        if (i == ss.y) { x0 = ss.x; x1 = std::max(ss.x, l); }
                        else if (i == se.y) { x0 = 0; x1 = se.x; }
                        else { x0 = 0; x1 = l; }
                        rs = RectF(position(Vector2I(x0, i)), positionEnd(Vector2I(x1, i))) & c;
                        if (rs) window.drawInvertRect(rs);
                    }
                }
            }
        }

        // Курсор мигает по реальному времени, а не по кадрам
        if (enabled() && window.active() == this && !disableCursor() && window.isCursorVisible())
        {
            Vector2F v = position(selEnd());
            RectF r(v.x, v.y, v.x + (insertMode() ? 1 : 5), v.y + h - interval - 1);
            if (r) window.drawInvertRect(r);
        }
    }
}

Vector2I View::position(Vector2F pos) const
{
    if (editView())
    {
        Lines* l = _value ? _value->_lines : nullptr;
        int lc = l ? l->count() : 0;
        if (!multiLine() && lc > 1) lc = 1;
        float interval = this->interval();
        float h = lineHeight();
        h += interval;
        float maxh = h * lc - interval;
        RectF c = gclient();
        float y0 = c.a.y, x0 = c.a.x;
        if (_vAlign == alBottom) y0 = c.b.y - maxh + 1;
        else if (_vAlign == alCenter) y0 = round((c.a.y + c.b.y - maxh + 1) / 2);
        y0 += parallY();
        int j = (int)((pos.y - y0) / h);
        ustring* s = l && j >= 0 && j < lc ? l->at(j) : &sEmpty;
        int sc = s->count();
        if (_hAlign == alRight)
        {
            RectF rr = tr.textRect(*s, 0, 0, *_fontName, _fontSize, _fontStyle);
            x0 = c.b.x - rr.w() + 1;
        }
        else if (_hAlign == alCenter)
        {
            RectF rr = tr.textRect(*s, 0, 0, *_fontName, _fontSize, _fontStyle);
            x0 = round((c.a.x + c.b.x - rr.w() + 1) / 2);
        }
        x0 += parallX();
        float dx = pos.x - x0;
        int i = 0;
        for (; dx > 0; i++)
        {
            Uint32 sym = i < sc ? s->at(i) : chSpace;
            RectF sr = tr.symbolRect(sym, 0.0f, 0.0f, *_fontName, _fontSize, _fontStyle);
            dx -= sr.w();
        }
        return { i, j };
    }
    return {};
}

RectF View::positionRect(Vector2I pos) const
{
    if (editView())
    {
        Lines* l = _value ? _value->_lines : nullptr;
        int lc = l ? l->count() : 0;
        if (!multiLine() && lc > 1) lc = 1;
        float interval = this->interval();
        float h = lineHeight();
        h += interval;
        float maxh = h * lc - interval;
        RectF c = gclient();
        float y0 = c.a.y, x0 = c.a.x;
        if (_vAlign == alBottom) y0 = c.b.y - maxh + 1;
        else if (_vAlign == alCenter) y0 = round((c.a.y + c.b.y - maxh + 1) / 2);
        y0 += parallY();
        if (pos.y < 0) pos.y = 0; //else if (pos.y >= lc) pos.y = lc - 1;
        Vector2F res;
        res.y = y0 + h * pos.y;
        ustring* s = l && pos.y >= 0 && pos.y < lc ? l->at(pos.y) : &sEmpty;
        int sc = s->count();
        float w = 0;
        if (_hAlign == alRight)
        {
            RectF rr = tr.textRect(*s, 0, 0, *_fontName, _fontSize, _fontStyle);
            w = rr.w();
            x0 = c.b.x - w + 1;
        }
        else if (_hAlign == alCenter)
        {
            RectF rr = tr.textRect(*s, 0, 0, *_fontName, _fontSize, _fontStyle);
            w = rr.w();
            x0 = round((c.a.x + c.b.x - w + 1) / 2);
        }
        x0 += parallX();
        res.x = x0;
        float dx;
        if (pos.x >= 0 && pos.x < sc) dx = tr.symbolRect(s->at(pos.x), 0, 0, *_fontName, _fontSize, _fontStyle).w();
        else dx = tr.textRect(" ", 0, 0, *_fontName, _fontSize, _fontStyle).w();
        if (pos.x <= 0)
        {
            Vector2F end(res.x + dx - 1, res.y + h - interval - 1);
            return RectF(res, end);
        }
        if (pos.x >= sc)
        {
            if (_hAlign == alLeft)
            {
                RectF rr = tr.textRect(s->substr(0, pos.x), 0, 0, *_fontName, _fontSize, _fontStyle);
                w = rr.w() + dx * std::max(pos.x - sc, 0);
            }
            res.x += w;
            Vector2F end(res.x + dx - 1, res.y + h - interval - 1);
            return RectF(res, end);
        }
        RectF rr = tr.textRect(s->substr(0, pos.x), 0, 0, *_fontName, _fontSize, _fontStyle);
        w = rr.w();
        res.x += w;
        Vector2F end(res.x + dx - 1, res.y + h - interval - 1);
        return RectF(res, end);
    }
    RectF c = gclient();
    float dx = 8, dy = lineHeight();
    Vector2F res(
        _hAlign == alRight ? c.b.x - dx : _hAlign == alCenter ? round((c.a.x + c.b.x - dx) / 2) : c.a.x,
        _vAlign == alBottom ? c.b.y - dy : _vAlign == alCenter ? round((c.a.y + c.b.y - dy) / 2) : c.a.y);
    return RectF(res.x, res.y, res.x + dx - 1, res.y + dy - 1) + parall();
}

void GLWindow::mainInit()
{
    _main = new View(1.0f, 1.0f, _width - 1.0f, _height - 1.0f, LightGray, bsNone);
    _main->showGradient(false);
    _main->disableResize(true);
    _main->disableMove(true);
    _main->name(new ustring("main"));
    tagLink(_main);
}

void View::alignTableSync(int idx1, int idx2)
{
    int c = count();
    if (idx1 < 0 || idx1 >= c) return;
    View* v = at(idx1), *vt = v;
    v->align();
    if (idx2 < 0 || idx2 >= v->count()) return;
    v = v->at(idx2);
    for (int i = 0; i < c; i++)
    {
        View* vr = at(i);
        if (i == idx1 || !vr->container() || vr->service()) continue;
        if (idx2 < vr->count()) 
        {
            View* vv = vr->at(idx2);
            float coord;
            if (vt->alignHoriz()) coord = v->rect().w(); else coord = v->rect().h();
            RectF r = vv->rect();
            if (vr->alignHoriz()) r.w(coord); else r.h(coord);
            vv->rect(r);
        }
        vr->align();
    }
}

void View::parallTableSync(int idx)
{
    int c = count();
    if (idx < 0 || idx >= c) return;
    View* v = at(idx);
    for (int i = 0; i < c; i++)
    {
        if (i == idx || !v->container() || v->service()) continue;
        View* vv = at(i);
        if (alignHoriz()) vv->_parall.y = v->_parall.y; 
        else vv->_parall.x = v->_parall.x;
    }
}

void View::table(bool table, DataTag* value)
{
    _flags.set(7, table); //7 table
    if (table)
    {
        interval(0);
        _flags.set(1, true); //1  container
        _flags.set(2, true); //2  alignHoriz
        _flags.set(3, true); //3  alignClient
        clear();
        RGBAColor col = White;
        showGradient(false);
        color(Gray);
        if (value)
        for (int i = 0, c = value->count(); i < c; i++)
        {
            DataTag* v = value->at(i);
            for (int j = 0, cc = v->count(); j < cc; j++)
            {
                View* vert;
                if (j >= count())
                {
                    vert = new View(ERectF, col, bsNone);
                    vert->_flags.set(1, true);  //1  container
                    vert->_flags.set(2, false); //2  alignHoriz
                    vert->_flags.set(3, true);  //3  alignClient
                    vert->_flags.set(10, true); //10 alignUnvisible
                    vert->showActiveGround(false);
                    vert->interval(2);
                    vert->color(Gray);
                    vert->showGradient(false);
                    vert->drawBack(true);
                    vert->disableMove(true);
                    vert->disableParallX(true);
                    vert->disableServiceB(true);
                    vert->disableResizeL(true);
                    vert->name("vert");
                    ((VIEW*)this)->add(vert);
                }
                else vert = at(j);
                View* hor = new View(ERectF, col, bsNone);
                hor->_flags.set(5, true);  //5 cellMode
                hor->multiLine(false);
                hor->editView(true);
                hor->showGradient(false);
                hor->inEdit(false);
                hor->value(v ? v->at(j) : nullptr);
                hor->disableMove(true);
                hor->showActiveGround(true);
                hor->disableResize(true);
                hor->disableService(true);
                hor->disableParallX(true);
                hor->disableParallY(true);
                if (v) hor->value()->update();
                hor->name("text");
                hor->margin(RectF(0, 0, 0, 0));
                if (!i)
                {
                    hor->color(LightGray);
                    hor->readOnly(true);
                }

                View* cell = new View(ERectF, col, bsNone);
                cell->container(true);
                cell->alignHoriz(true);
                cell->interval(0);
                cell->editView(false);
                cell->inEdit(false);
                cell->disableCursor(true);
                cell->disableMove(true);
                cell->showGradient(false);
                //cell->disableResizeL(true);
                //cell->disableResizeR(true);
                //cell->disableResizeT(true);
                cell->disableResize(true);
                cell->disableService(true);
                cell->disableFocus(true);
                cell->disableParallX(true);
                cell->disableParallY(true);
                cell->name("cell");
                if (!i)
                {
                    cell->readOnly(true);
                    cell->disableCursor(true);
                    cell->disableCurParY(true);
                    cell->disableCurParX(true);
                }
                cell->alignProp(true);
                cell->add(hor);

                if (i)
                for (int k = 0; k < 3; k++)
                {
                    View* button = new View(ERectF, col, bsNone);
                    button->editView(false);
                    button->showGradient(false);
                    button->inEdit(false);
                    ustring fname = rootPath + (k == 0 ? "Res\\list.png" : k == 1 ? "Res\\open.png" : "Res\\edit.png");
                    button->image(new ImageData(fname));
                    button->imageAlign(iaScale);
                    button->showActiveGround(true);
                    button->disableResize(true);
                    button->disableService(true);
                    button->disableHProp(true);
                    button->disableVProp(true);
                    button->disableParallX(true);
                    button->disableParallY(true);
                    button->name(ustring("image") + (Uint32)k);

                    cell->add(button);
                }

                vert->add(cell);
                //vert->add(hor);
            }
        }
    }
    reCalcRects();
}

void View::reAlign()
{
    for (int i = 0; i < count(); i++)
    {
        View* v = at(i);
        v->reAlign();
    }
    anchors();
    align();
}

void reCalcRectsView(View* r)
{
    for (int i = 0; i < r->count(); i++)
    {
        View* v = r->at(i);
        v->reCalcRects();
    }
    r->setAutoRect();
}

void View::reCalcRects()
{
    reCalcRectsView(this);
    reAlign();
}

RectF View::clientRect() const
{
    View* r = root();
    if (!r) return ERectF;
    View* r2 = r->root();
    if (!r2 || !r2->table()) return r->gclient();
    int idx = index();
    if (idx < 0) return r->gclient();
    if (idx == 0) return grect();
    RectF res = r->gclient();
    if (r->container())
    {
        RectF gr = r->at(0)->rect();
        if (r->alignHoriz()) res.a.x += gr.w() + r->interval();
        else res.a.y += gr.h() + r->interval();
    }
    return res;
}

void View::onMouseDoubleClickInternal()
{
    if (cellMode() && !multiLine())
    {
        if (inEdit())
        {
            enterKey();
        }
        else
        {
            inEdit(true);
            int sc = lcount(0);
            parall(Z_V2F);
            selStart(Z_V2I);
            selEnd(Vector2I(sc, 0));
        }
    }
    event().handled = true;
}

bool View::inAlign() { return window.inAlign(); }
void View::inAlign(bool inAlign) { window.inAlign(inAlign); }

size_t GetProcessMemoryUsage() {
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize;  // физическая память (можно заменить на PrivateUsage)
    }
    return 0;
}

ImageData* imReplaceAll = new ImageData(rootPath + "Res\\ReplaceAll.png", true);
ImageData* imReplace = new ImageData(rootPath + "Res\\FindReplace.png", true);
ImageData* imFind = new ImageData(rootPath + "Res\\Find.jpg", -1, -1, true);
ImageData* imCheckTrue = new ImageData(rootPath + "Res\\CheckTrue.png", -1, -1, true);
ImageData* imCheckFalse = new ImageData(rootPath + "Res\\CheckFalse.png", -1, -1, true);
ImageData* imList = new ImageData(rootPath + "Res\\List.jpg", -1, -1, true);

BEGIN(ItemImage, public View)
public:
    ItemImage(ImageData* image = nullptr)
    {
        this->image(image);
        imageAlign(iaCenter);
        disableScroll(true);
        disableMove(true);
        disableResize(true);
        disableSelect(true);
        disableHProp(true);
        disableVProp(true);
    }
    virtual Vector2F autoSize() const override
    {
        RectF m = margin();
        float s = lineHeight();
        float w = s + m.a.x + m.b.x, h = s + m.a.y + m.b.y;
        return { w, h };
    }
    ItemImage* clone() { return (ItemImage*)View::clone(); }
END(ItemImage)

BEGIN(ListButton, public ItemImage)
public:
    ListButton(View* list = nullptr, View* context = nullptr) : ItemImage(imList)
    {
        name("ListButton");
        if (list) list->context(context);
        item(list);
    }
    virtual void onMouseLeftPressedInternal() override
    {
        View* it = item();
        if (it)
        {
            it->visible(true);
            it->setAutoRect();
            Vector2F b = rect().b + offs();
            it->moveRect(Vector2F(b.x - it->rect().dxy().x, b.y + 3));
            it->disableAlign(true);
            if (main()->find(it) < 0) main()->add(it);
            it->active(true);
        }
        event().handled = true;
    }
    virtual void item(View* item) override
    {
        ItemImage::item(item);
        if (item)
        {
            item->beforeRemove();
            item->visible(false);
            item->context(context());
        }
    }
    virtual View* item() const override { return ItemImage::item(); }
    virtual View* context() const override { return ItemImage::context(); }
    virtual void context(View* context) override
    {
        ItemImage::context(context);
        if (item()) item()->context(context);
    }
    View* context() { return ItemImage::context(); }
END(ListButton)

BEGIN(LineEdit, public View)
public:
    LineEdit(float w = -1, ustring text = "", RGBAColor color = Transp, RGBAColor fontColor = RGBAColor(0, 0, 100))
    {
        disableScroll(true);
        disableMove(true);
        disableResize(true);
        disableVProp(true);
        showActiveGround(true);
        editView(true);
        multiLine(false);
        highlighting(true);
        alignBorder(false);
        borderStyle(bsConcave);
        value(new DataTag(new Lines, deText));
        name("LineEdit");
        this->color(color);
        this->fontColor(fontColor);
        disableEOLn(false);
        value(new DataTag(new Lines(&text)));
        if (w > 0)
        {
            Vector2F s = autoSize();
            _rect = RectF(0, 0, w - 1, s.y);
        }
    }
    LineEdit* clone() const { return (LineEdit*)View::clone(); }
END(LineEdit)
        
BEGIN(Console, public View)
public:
    Console(float w = 100, float h = 100, RGBAColor color = LightGray, Lines* lines = nullptr)
    {
        _rect = RectF(0, 0, w - 1, h - 1);
        disableMove(true);
        disableResize(false);
        if (!lines) lines = new Lines("");
        value(new DataTag(lines, deText));
        editView(true);
        multiLine(true);
        highlighting(true);
        name("Console");
        borderStyle(bsNone);
        this->color(color);
        showGradient(false);
        showActiveGround(false);
    }
    Console* clone() const { return (Console*)View::clone(); }
END(Console)

BEGIN(VGroup, public View)
public:
    VGroup(float w = 100, float h = 100, RGBAColor color = Transp)
    {
        _rect = RectF(0, 0, w - 1, h - 1);
        disableScroll(true);
        disableMove(true);
        disableSelect(true);
        disableResizeL(true);
        disableResizeR(true);
        borderStyle(bsNone);
        container(true);
        alignHoriz(false);
        alignProp(true);
        alignClient(true);
        showActiveGround(false);
        name("VGroup");
        this->color(color);
    }
    VGroup* clone() const { return (VGroup*)View::clone(); }
END(VGroup)

BEGIN(HGroup, public View)
public:
    HGroup(float w = 100, float h = 100, RGBAColor color = Transp)
    {
        _rect = RectF(0, 0, w - 1, h - 1);
        disableScroll(true);
        disableMove(true);
        disableSelect(true);
        disableResizeT(true);
        disableResizeB(true);
        borderStyle(bsNone);
        container(true);
        alignHoriz(true);
        alignProp(true);
        alignClient(true);
        showActiveGround(false);
        name("HGroup");
        this->color(color);
    }
    HGroup* clone() const { return (HGroup*)View::clone(); }
END(HGroup)

BEGIN(Button, public View)
protected:
    EventPtr _onClick;
public:
    Button(ImageData* image = nullptr, ustring caption = "", EventPtr onClick = nullptr, RGBAColor color = Transp)
    {
        disableScroll(true);
        disableMove(true);
        disableResize(true);
        disableSelect(true);
        disableHProp(true);
        disableVProp(true);
        container(true);
        alignHoriz(true);
        alignClient(true);
        alignBorder(true);
        borderStyle(bsConvex);
        name("Button");
        showActiveGround(true);

        View* p = new ItemImage(image);
        View* t = new LineEdit(-1, caption);
        p->showDisableGround(false);
        t->showDisableGround(false);
        p->color(Transp);
        t->color(Transp);

        t->borderStyle(bsNone);
        t->name("ButtonText");
        t->enabled(false);

        p->borderStyle(bsNone);
        p->name("ButonPict");
        p->enabled(false);
        p->visible(image);

        add(p);
        add(t);

        align();

        this->color(color);
        _onClick = onClick;
    }
public:
    virtual View* pict() const { return at(0); }
    virtual View* text() const { return at(1); }
    virtual ImageData* picture() const { return pict()->image(); }
    virtual void picture(ImageData* image)
    { 
        pict()->visible(image);
        pict()->image(image);
    }
    virtual ustring caption() const { return text()->value()->asString(); }
    virtual void caption(ustring* caption) { return text()->value(new DataTag(new Lines(caption), deText)); }
    EventPtr onClick() const { return _onClick; }
    void onClick(EventPtr onClick) { _onClick = onClick; }
    Button* clone() const { return (Button*)View::clone(); }
public:
    virtual void onMouseLeftPressedInternal() override
    {
        borderStyle(bsConcave);
        event().handled = true;
    }
    virtual void onMouseLeftReleasedInternal() override
    {
        borderStyle(bsConvex);
        event().handled = true;
        if (onClick()) onClick()(this);
    }
    virtual void onKeyPressedInternal()
    {
        Event& e = event();
        if (e.key == GLFW_KEY_ENTER) onMouseLeftReleasedInternal();
        else View::onKeyPressedInternal();
    }
    virtual void onMouseLeaveInternal() override
    {
        borderStyle(bsConvex);
    }
END(Button)

BEGIN(ButtonM, public Button)
public:
    ButtonM(ImageData* image = nullptr, ustring caption = "", EventPtr onClick = nullptr, RGBAColor color = Transp) :
        Button(image, caption, onClick, color) {}
    virtual void onMouseEnterInternal() override { active(true); }
END(ButtonM)

BEGIN(MenuItem, public Button)
public:
    MenuItem(ImageData* image = nullptr, ustring caption = "", EventPtr onClick = nullptr, RGBAColor color = Transp, View* item = nullptr) : Button(image, caption, onClick, color)
    {
        borderStyle(bsNone);
        _item = nullptr;
        tagSet(&_item, item);
        name("MenuItem");
        showActiveGround(true);
    }
    MenuItem* clone() const { return (MenuItem*)VIEW::clone(); }
    virtual void onEnterInternal() override;
    virtual void checkContext()
    {
        View* c = getContext();
        if (c)
        {
            DataTag* v = c->value();
            if (!v)
            {
                v = new DataTag(new Lines(""));
                c->value(v);
            }
            v->lines(new Lines(caption()), true, selStart(), selEnd(), squareSel(), insertMode());
            v->validate();
            View* r = c->root();
            if (r && r->count() && dynamic_cast<ItemImage*>(r->at(0)))
            {
                ItemImage* im = dynamic_cast<ItemImage*>(r->at(0));
                ImageData* id = picture();
                im->image(id);
                im->visible(id);
                r->align();
            }
            active(false);
            main()->setInvisibleTempWindows(nullptr);
        }
    }
    virtual void onMouseLeftPressedInternal() override 
    { 
        checkContext();
        Event& e = event();
        if (onClick()) onClick()(this);
        else View::onMouseLeftPressedInternal();
        e.handled = true;
    }
    virtual void onMouseLeftReleasedInternal() override { event().handled = true; }
    virtual void onKeyPressedInternal()
    {
        Event& e = event();
        if (e.key == GLFW_KEY_ENTER) 
        {
            checkContext();
            if (onClick()) onClick()(this); 
        }
        else View::onKeyPressedInternal();
    }
    virtual void onMouseEnterInternal() override
    {
        onEnterInternal();
    }
    virtual void onMouseLeaveInternal() override {}
    MenuItem* clone() { return (MenuItem*)View::clone(); }
END(MenuItem)

BEGIN(HButtonGroup, public HGroup)
public:
    HButtonGroup(RGBAColor color = Transp, bool tempWindow = false, View* context = nullptr) : HGroup(-1, -1, color)
    {
        interval(1);
        disableVProp(true);
        showActiveGround(false);
        name("HButtonGroup");
        this->tempWindow(tempWindow);
        this->context(context);
    }
    HButtonGroup* clone() const { return (HButtonGroup*)View::clone(); }
END(HButtonGroup)

BEGIN(VButtonGroup, public VGroup)
public:
    VButtonGroup(RGBAColor color = Transp, bool tempWindow = true, View* context = nullptr) : VGroup(-1, -1, color)
    {
        interval(1);
        alignBorder(true);
        showActiveGround(false);
        name("VButtonGroup");
        this->tempWindow(tempWindow);
        this->context(context);
    }
END(VButtonGroup)

void MenuItem::onEnterInternal()
{
    //active(true);
    if (item() && root())
    {
        View* root = this;
        while (root && !dynamic_cast<HButtonGroup*>(root) && !dynamic_cast<VButtonGroup*>(root)) root = root->root();
        if (!root) root = this;
        RectF r = root->grect();
        RectF rr = grect();
        Vector2F p;
        if (root->alignHoriz())
        {
            p.x = rr.a.x;
            p.y = r.b.y + 1;
        }
        else
        {
            p.x = r.b.x + 1;
            p.y = rr.a.y;
        }
        View* item = this->item();
        item->disableAlign(true);
        item->visible(true);
        main()->setInvisibleTempWindows(item);
        if (main()->find(item) < 0) main()->add(item);
        item->reCalcRects();
        item->moveRect(p);
        window.mouseChange();
    }
    else main()->setInvisibleTempWindows(this);
}

BEGIN(LineEditList, public HButtonGroup)
public:
    LineEditList(float w = -1, MenuItem* item = nullptr, RGBAColor color = Transp, View* list = nullptr)
    {
        disableScroll(true);
        disableMove(true);
        disableResize(true);
        disableSelect(true);
        disableVProp(true);
        container(true);
        alignHoriz(true);
        alignClient(true);
        alignBorder(true);
        borderStyle(bsConvex);
        name("LineEditList");
        showActiveGround(true);

        View* t = new LineEdit(-1, item ? item->caption() : sEmpty);
        View* p = new ListButton(list);
        if (w <= 0) w = 150;
        RectF m = margin();
        rect(0, 0, w - 1, lineHeight() + m.a.y + m.b.y);

        p->context(t);

        View* im = new ItemImage;
        im->borderStyle(bsNone);
        im->enabled(false);
        im->image(item->picture());
        im->visible(im->image());

        insert(-1, &im);
        insert(-1, (View**)&t);
        insert(-1, (View**)&p);
        //align();

        p->showDisableGround(false);
        t->showDisableGround(false);
        p->color(Transp);
        t->color(Transp);

        t->borderStyle(bsNone);
        t->name("LineEditText");

        p->borderStyle(bsNone);
        p->name("LineEditPict");

        align();

        this->color(color);
    }
public:
    virtual View* pict() const { return at(0); }
    virtual View* text() const { return at(1); }
    virtual ImageData* picture() const { return pict()->image(); }
    virtual void picture(ImageData* image) { pict()->image(image); }
    virtual ustring caption() const { return text()->value()->asString(); }
    virtual void caption(ustring* caption) { return text()->value(new DataTag(new Lines(caption), deText)); }
    LineEditList* clone() const { return (LineEditList*)HButtonGroup::clone(); }
END(LineEditList)

BEGIN(Checker, public ItemImage)
public:
    Checker(float w = 20, float h = 20, bool check = false)
    {
        showActiveGround(true);
        alignBorder(false);
        name("Checker");
        value(new DataTag((double)check, deBool));
    }
    virtual void drawBackground() override
    {
        image(check() ? imCheckTrue : imCheckFalse);
        View::drawBackground();
    }
    virtual void onMouseLeftPressedInternal()
    {
        check(!check());
        event().handled = true;
    }
    virtual void onKeyPressedInternal()
    {
        Event& e = event();
        if (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_SPACE) onMouseLeftPressed();
        else View::onKeyPressedInternal();
    }
    virtual bool check() const { return _value ? _value->asBool() : false; }
    virtual void check(bool check) { value()->setValue(check, deBool); }
    Checker* clone() const { return (Checker*)View::clone(); }
END(Checker)

BEGIN(CheckText, public View)
public:
    CheckText(ustring caption = "", bool check = false, bool dir = true, RGBAColor color = Transp) : View()
    {
        disableScroll(true);
        disableMove(true);
        disableResize(true);
        disableSelect(true);
        disableVProp(true);
        container(true);
        alignHoriz(true);
        alignClient(true);
        alignBorder(false);
        borderStyle(bsNone);
        showActiveGround(true);
        name("CheckText");

        Checker* p = new Checker;
        View* t = new LineEdit(-1, caption, Transp);
        p->showDisableGround(false);
        t->showDisableGround(false);

        p->color(Transp);

        t->borderStyle(bsNone);
        t->enabled(false);

        p->borderStyle(bsNone);
        p->check(check);
        p->enabled(false);

        if (dir) { add(p); add(t); } else { add(t); add(p); }

        align();
        this->color(color);
    }
    virtual void onMouseLeftPressedInternal() override
    {
        pict()->onMouseLeftPressedInternal();
        event().handled = true;
    }
    virtual void onKeyPressedInternal()
    {
        Event& e = event();
        if (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_SPACE) onMouseLeftPressed();
        else View::onKeyPressedInternal();
    }
public:
    virtual Checker* pict() const
    { 
        if (dynamic_cast<Checker*>(at(0))) return (Checker*)at(0);
        return (Checker*)at(1);
    }
    virtual View* text() const
    { 
        if (dynamic_cast<Checker*>(at(0))) return (Checker*)at(1);
        return (Checker*)at(0);
    }
    virtual ustring caption() const { return text()->value()->asString(); }
    virtual void caption(ustring* caption) { return text()->value(new DataTag(new Lines(caption), deText)); }
    virtual bool check() const { return pict()->check(); }
    virtual void check(bool check) { pict()->check(check); }
    CheckText* clone() { return (CheckText*)View::clone(); }
END(CheckText)

ImageData* imStone = new ImageData(rootPath + "Res\\Texture 1.jpg");
ImageData* imStone1 = new ImageData(rootPath + "Res\\Texture 2.jpg");
ImageData* imStone2 = new ImageData(rootPath + "Res\\Texture 3.jpg");

void onReplaceAllClick(View*);
void onReplaceClick(View*);
void onFindClick(View*);

VGroup* vf;
LineEdit* tfind;
LineEdit* trepl;
CheckText* cs;
CheckText* rs;

bool isImageFile(const ustring& filePath)
{
    // Получаем расширение файла
    std::string utf8Path = filePath.utf8();
    size_t dotPos = utf8Path.find_last_of('.');
    if (dotPos == std::string::npos) return false;

    std::string ext = utf8Path.substr(dotPos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    // Расширения изображений, которые поддерживает stb_image
    return (ext == "jpg" || ext == "jpeg" || ext == "png" ||
        ext == "bmp" || ext == "gif" || ext == "tga" ||
        ext == "psd" || ext == "hdr" || ext == "pic" ||
        ext == "ppm" || ext == "pgm" || ext == "pbm");
}

BEGIN(Edit, public View)
protected:
    Lines* _origin = nullptr;
    View* _console = nullptr;
public:
    Edit(float w = 100, float h = 100, ustring dir = "", Console* console = nullptr, RGBAColor color = White)
    {
        _console = console;
        _rect = RectF(0, 0, w - 1, h - 1);
        name("Edit");
        disableMove(true);
        editView(true);
        multiLine(true);
        highlighting(true);
        canChangeComposition(false);
        image(imStone);
        imageAlign(iaMosaic);
        this->color(color);
        disableActiveLines(false);
        loadFromFile(dir);
    }
public:
    virtual void onMouseDoubleClickInternal() override
    {
        enterKey();
    }

    virtual void onKeyPressedInternal() override
    {
        Event& e = event();
        if (e.key == GLFW_KEY_F3)
        {
            onFindClick(this);
            e.handled = true;
        }
        else if (e.key == GLFW_KEY_F4)
        {
            onReplaceClick(this);
            e.handled = true;
        }
        else if (e.key == GLFW_KEY_F && window.control())
        {
            tfind->active(true);
            e.handled = true;
        }
        else if (e.key == GLFW_KEY_R && window.control())
        {
            trepl->active(true);
            e.handled = true;
        }
        else if (e.key == GLFW_KEY_S && window.control())
        {
            rename();
            e.handled = true;
        }
        else if (e.key == GLFW_KEY_W && window.control())
        {
            _console->active(true);
            e.handled = true;
        }
        else View::onKeyPressedInternal();
    }

    virtual void enterKey() override
    {
        int i = selEnd().y;
        Lines* l = lines();
        if (i >= 0 && i < l->count())
        {
            ustring old = getDir();
            ustring name = *_origin->at(i);

            if (old.count() == 3)
            {
                if (name == "..")
                {
                    window.title("Disks");
                    l->clear();
                    l->history(new History);
                    getReadyDrives(*l);
                    tagSet(&_origin, l->clone());
                    selStart(Z_V2I);
                    selEnd(Z_V2I);
                    scrollTo();
                    readOnly(true);
                    return;
                }
                if (name.count() == 1)
                {
                    readOnly(false);
                    name += ":\\";
                    setDir(name);
                    name = getDir();
                    window.title(name);
                    l->loadFromFile(name);
                    l->history(new History);
                    l->isSorting(true);
                    l->isSorting(false);
                    ustring* s = new ustring("..");
                    s->readOnly(true);
                    l->insert(0, s);
                    tagSet(&_origin, l->clone());
                    selStart(Z_V2I);
                    selEnd(Z_V2I);
                    scrollTo();
                    return;
                }
            }

            ustring dir = old + name;
            if (isDir(dir))
            {
                readOnly(false);
                setDir(dir);
                dir = getDir();
                window.title(dir);
                l->loadFromFile(dir);
                l->history(new History);
                l->isSorting(true);
                l->isSorting(false);
                ustring* s = new ustring("..");
                s->readOnly(true);
                l->insert(0, s);
                tagSet(&_origin, l->clone());
                selStart(Z_V2I);
                selEnd(Z_V2I);
                if (name == "..")
                {
                    ustring file = getLastPartWithExtension(old);
                    int idx = l->find(&file);
                    if (idx >= 0) _selStart.y = _selEnd.y = idx;
                }
                scrollTo();
            }
        }
    }

    virtual void rename()
    {
        Lines* l = lines();
        Lines* c = _console ? _console->lines() : nullptr;
        int cc = _origin->count();
        if (cc != l->count())
        {
            c->add(new ustring("Internal error"));
            return;
        }
        for (int i = 0; i < cc; i++)
        {
            try
            {
                ustring ss = fileRename(*_origin->at(i), *l->at(i), true);
                *l->at(i) = ss;
                _origin->at(i, new ustring(*l->at(i)));
            }
            catch (const std::runtime_error& e)
            {
                if (c) c->add(new ustring(e.what()));
            }
        }
    }

    virtual void loadFromFile(const ustring& path)
    {
        setDir(path);
        ustring dir = getDir();
        Lines* l = new Lines();
        l->loadFromFile(dir);
        l->history(new History);
        l->isSorting(true);
        l->isSorting(false);
        ustring* s = new ustring("..");
        l->insert(0, s);
        tagSet(&_origin, l->clone());

        value(new DataTag(l));
        lines()->at(0)->readOnly(true);
    }
    virtual ~Edit() { tagFree(_origin); }
    virtual void onMouseRightPressedInternal() override
    {
        View::onMouseLeftPressedInternal();
        ustring* s = _origin->at(selEnd().y);
        if (s)
        {
            VGroup* g;
            if (!context())
            {
                g = new VGroup(350, 400);
                context(g);
                g->name("info");
                RectF r = g->client();
                RectF m = g->margin();
                Console* c = new Console(999999, 300);

                c->readOnly(true);
                c->disableEOLn(true);
                c->disableScroll(true);
                c->readOnly(true);
                c->name("info_console");
                c->visible(true);
                c->active(true);
                c->color(Transp);
                c->borderStyle(bsNone);

                g->alignProp(false);
                g->topWindow(true);
                g->disableMove(false);
                g->disableScroll(false);
                g->disableResize(false);
                g->borderStyle(bsConcave);
                g->tempWindow(true);
                g->disableAlign(true);
                g->color(RGBAColor(100, 200, 250));
                g->add(c);
                main()->add(g);
            }
            else g = (VGroup*)context();

            Event& e = event();
            g->parall(Z_V2F);
            g->moveRect(Vector2F(e.mouseX, e.mouseY) - g->offs());
            g->visible(true);
            Console* c = (Console*)g->at(g->count() - 1);
            c->parall(Z_V2F);
            c->selStart(Z_V2I);
            c->selEnd(Z_V2I);
            Lines* sl = getExtendedFileInfo(getDir() + *s);
            c->value(new DataTag(new Lines(sl)));
            Lines* l = c->lines();
            float h = 10;
            int cc = l->count();
            if (cc)
            {
                RectF m = c->margin();
                h = (c->lineHeight() + c->interval()) * cc - interval() + m.a.y + m.b.y;
            }
            RectF r = c->rect();
            r.b.y = r.a.y + h;
            c->rect(r);
            g->align();
            if (isImageFile(*s))
            {
                ImageData* id = new ImageData(getDir() + *s);
                View* pict = new View(0, 0, 150, (float)(150.0 * id->height() / id->width()), Transp, bsNone);
                pict->image(id);
                pict->imageAlign(iaClient);
                pict->alignBorder(false);
                pict->disableHProp(true);
                pict->disableVProp(true);
                pict->disableMove(true);
                pict->disableScroll(true);
                View* oldPict = g->at(0);
                if (oldPict && oldPict->image())
                {
                    oldPict->beforeRemove();
                    g->remove(0, 1);
                }
                g->insert(0, &pict);
                g->align();
                pict->active(true);
            }
            else
            {
                View* oldPict = g->at(0);
                if (oldPict && oldPict->image())
                {
                    oldPict->beforeRemove();
                    g->remove(0, 1);
                }
                c->active(true);
            }
            e.handled = true;
        }
    }
END(Edit)

Edit* edit;

void onFindClick(View*)
{
    Vector2I pos = edit->selStart();
    if (pos != edit->selEnd()) pos.x++;
    Lines* l = edit->lines();
    if (!l->count()) return;
    bool fcs = cs->check();
    bool frs = rs->check();
    ustring str;
    if (!fcs && !frs)
    {
        str = *l->at(pos.y);
        str.lower();
    }
    ustring find = tfind->value()->asString();
    if (find == "") return;
    if (!fcs && !frs) find.lower();
    int y = pos.y, x = pos.x, i = 0;
    while (true)
    {
        if (frs)
        {
            FindPos p = regexpSearch(*l->at(y), x, find, fcs);
            if (p.a >= 0)
            {
                edit->selStart(Vector2I(p.a, y));
                edit->selEnd(Vector2I(p.b, y));
                edit->scrollTo();
                break;
            }
        }
        else
        {
            int idx = fcs ? l->at(y)->find(find, 0, -1, x) : str.find(find, 0, -1, x);
            if (idx >= 0)
            {
                edit->selStart(Vector2I(idx, y));
                edit->selEnd(Vector2I(idx + find.count(), y));
                edit->scrollTo();
                break;
            }
        }
        x = 0;
        i++;
        if (i > l->count()) break;
        y++;
        if (y >= l->count()) y = 0;
        if (!fcs && !frs)
        {
            str.readOnly(false);
            str = *l->at(y);
            str.lower();
        }
    }
}

void onReplaceClick(View*)
{
    Vector2I pos = edit->selStart();
    Lines* l = edit->lines();
    if (!l->count()) return;
    bool fcs = cs->check();
    bool frs = rs->check();
    ustring str;
    if (!fcs && !frs)
    {
        str = l->at(pos.y)->substr(pos.x, -1);
        str.lower();
    }
    ustring find = tfind->value()->asString();
    if (!fcs && !frs) find.lower();
    ustring repl = trepl->value()->asString();
    if (find == repl || find == "") return;
    int y = pos.y, x = pos.x, i = 0;
    History* h = l->history();
    if (!h)
    {
        h = new History();
        l->history(h);
    }
    l->eventStart(edit->selStart(), edit->selStart(), edit->squareSel(), edit->insertMode());
    while (true)
    {
        if (frs)
        {
            l->operNew(hoSet, y, l->at(y));
            int idx = regexpReplace(*l->at(y), x, -1, find, repl, fcs);
            if (idx >= 0)
            {
                edit->selStart(Vector2I(idx, y));
                edit->selEnd(Vector2I(idx, y));
                edit->scrollTo();
                l->operAfter(l->at(y));
                l->eventEnd(edit->selStart(), edit->selStart(), edit->squareSel(), edit->insertMode());
                break;
            }
            else l->operDelete();
        }
        else
        {
            int idx = fcs ? l->at(y)->find(find, 0, -1, x) : str.find(find, 0, -1, x);
            if (idx >= 0)
            {
                l->operNew(hoSet, y, l->at(y));
                l->at(y)->remove(idx, find.count());
                l->at(y)->insert(idx, repl.data(), repl.count());
                l->operAfter(l->at(y));
                edit->selStart(Vector2I(idx + repl.count(), y));
                edit->selEnd(Vector2I(idx + repl.count(), y));
                edit->scrollTo();
                l->eventEnd(edit->selStart(), edit->selStart(), edit->squareSel(), edit->insertMode());
                break;
            }
        }
        x = 0;
        i++;
        if (i > l->count()) break;
        y++;
        if (y >= l->count()) y = 0;
        if (!fcs && !frs)
        {
            str.readOnly(false);
            str = *l->at(y);
            str.lower();
        }
    }
}

void onReplaceAllClick(View*)
{
    Vector2I last = edit->selEnd();
    int x0 = last.x;
    Lines* l = edit->lines();
    if (!l->count()) return;
    bool fcs = cs->check();
    bool frs = rs->check();
    int from = last.x;
    ustring str;
    if (!frs && !fcs)
    {
        str = *l->at(last.y);
        str.lower();
    }
    ustring find = tfind->value()->asString();
    if (!fcs) find.lower();
    ustring repl = trepl->value()->asString();
    if (find == repl || find == "") return;
    int y = last.y, i = 0;
    History* h = l->history();
    if (!h)
    {
        h = new History();
        l->history(h);
    }
    l->eventStart(edit->selStart(), edit->selStart(), edit->squareSel(), edit->insertMode());
    while (true)
    {
        int to = i >= l->count() ? x0 : l->at(y)->count() - 1;
        if (frs)
        {
            l->operNew(hoSet, y, l->at(y));
            int idx = regexpReplace(*l->at(y), from, to, find, repl, fcs);
            if (idx >= 0)
            {
                edit->selStart(Vector2I(idx, y));
                edit->selEnd(Vector2I(idx, y));
                edit->scrollTo();
                l->operAfter(l->at(y));
                last.x = idx;
                last.y = y;
                from = idx;
            }
            else
            {
                l->operDelete();
                from = 0;
                i++;
                if (i > l->count()) break;
                y++;
                if (y >= l->count()) y = 0;
                if (!fcs && !frs)
                {
                    str.readOnly(false);
                    str = *l->at(y);
                    str.lower();
                }
            }
        }
        else
        {
            int idx = fcs ? l->at(y)->find(find, 0, -1, from, to) : str.find(find, 0, -1, from, to);
            if (idx >= 0)
            {
                l->operNew(hoSet, y, l->at(y));
                l->at(y)->remove(idx, find.count());
                l->at(y)->insert(idx, repl.data(), repl.count());
                l->operAfter(l->at(y));
                edit->selStart(Vector2I(idx + repl.count(), y));
                edit->selEnd(Vector2I(idx + repl.count(), y));
                edit->scrollTo();
                last.x = idx + repl.count();
                last.y = y;
                from = idx + repl.count();
            }
            else
            {
                from = 0;
                i++;
                if (i > l->count()) break;
                y++;
                if (y >= l->count()) y = 0;
                if (!fcs && !frs)
                {
                    str.readOnly(false);
                    str = *l->at(y);
                    str.lower();
                }
            }
        }
    }
    edit->selStart(last);
    edit->selEnd(last);
    edit->scrollTo();
    l->eventEnd(edit->selStart(), edit->selStart(), edit->squareSel(), edit->insertMode());
}
bool flOnExit = false;

void onExit(View*)
{
    flOnExit = true;
}

// ============================================================================
// ГЛАВНЫЙ ЦИКЛ
// ============================================================================
void setIconFromImage(GLFWwindow* window, const ustring& iconPath)
{
    GLFWimage images[1];
    images[0].pixels = stbi_load(iconPath.utf8().c_str(), &images[0].width, &images[0].height, 0, 4); // 4 канала (RGBA)
    if (images[0].pixels)
    {
        glfwSetWindowIcon(window, 1, images);
        stbi_image_free(images[0].pixels);
    }
}

void set_glfw_icon_from_resource(GLFWwindow* window, int resource_id) 
{
    HICON hIcon = (HICON)LoadImage(GetModuleHandle(NULL), MAKEINTRESOURCE(resource_id), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
    if (!hIcon) return;

    ICONINFO iconInfo;
    GetIconInfo(hIcon, &iconInfo);

    BITMAP bm;
    GetObject(iconInfo.hbmColor, sizeof(BITMAP), &bm);

    // Подготовка структуры для GLFW
    GLFWimage image;
    image.width = bm.bmWidth;
    image.height = bm.bmHeight;

    int size = image.width * image.height * 4;
    std::vector<unsigned char> pixels(size);

    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = image.width;
    bmi.bmiHeader.biHeight = -image.height; // Отрицательное, чтобы не переворачивать
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC hdc = GetDC(NULL);
    GetDIBits(hdc, iconInfo.hbmColor, 0, image.height, pixels.data(), &bmi, DIB_RGB_COLORS);
    ReleaseDC(NULL, hdc);

    // Windows использует BGRA, а GLFW хочет RGBA — меняем местами B и R
    for (int i = 0; i < size; i += 4) {
        std::swap(pixels[i], pixels[i + 2]);
    }

    image.pixels = pixels.data();
    glfwSetWindowIcon(window, 1, &image);

    // Чистим за собой ресурсы Windows
    DeleteObject(iconInfo.hbmColor);
    DeleteObject(iconInfo.hbmMask);
    DestroyIcon(hIcon);
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    //View* v = new View(RectF(0, 0, 400, 200), RGBAColor(0, 0, 0, 255), bsNone);
    //ImageData* id = readImage("res\\list.png");
    //v->image(id);
    //v->imageAlign(iaRightCenter);
    //v->container(true);
    //v->alignClient(false);
    //v->alignHoriz(true);
    ////v->interval(1);
    //v->showShadow(true);
    //v->name("table");
    //View* vv = new View(RectF(100, 50, 170, 120), RGBAColor(150, 150, 255, 255), bsConvex);
    //vv->showShadow(true);
    //vv->disableAlign(true);
    //v->add(vv);
    //ustring* name = new ustring("10");
    //vv->name(name);

    //Lines* lines = new Lines();
    //lines->loadFromFile("dim.hpp");
    //lines->history(new History);
    //v->value()->setValue(lines, deText);
    //v->value()->setValue(10.3, deDouble);
    //v->multiLine(true);
    //v->cellMode(true);
    //v->editView(true);
    //v->highlighting(true);
    //v->alignClient(true);
    //DataTag* dt = new DataTag;
    //TrimRam();
    //TrimRam();
    //size_t before = GetProcessMemoryUsage();
    //for (int i = 0; i < 40; i++)
    //{
    //    DataTag* v = new DataTag;
    //    dt->add(v);
    //    for (int j = 0; j < 5; j++)
    //    {
    //        DataTag* d = new DataTag(50 * i + j);
    //        v->add(d);
    //    }
    //}
    //TrimRam();
    //size_t after = GetProcessMemoryUsage();
    //if (after > before)
    //{
    //    size_t usage = after - before;
    //    edit->lines()->add(new ustring(ustring(std::to_string(usage))));
    //    before = after;
    //}
    //v->table(true, dt);
    //window.main()->add(v);
    //v->alignRB(true);
    //v->align();

    //View* main = window.main();

    imFind->size(4, 4);

    View* main = window.main();
    main->disableScroll(true);
    main->disableMove(true);
    main->disableSelect(true);
    main->disableParallX(true);
    main->disableParallY(true);
    main->borderStyle(bsNone);
    main->container(true);
    main->alignHoriz(false);
    main->alignProp(true);
    main->alignClient(true);
    main->color(White);
    main->name("main");

    ustring dir;
    loadClassFromFile<ustring>(dir, rootPath + "main.json");
    if (dir == "") dir = "e:\\Ready\\";
    window.title(getDir());

    HGroup* bottom = new HGroup(main->client().w(), 148);
    Console* console = new Console(600, bottom->client().h(), RGBAColor(230, 255, 230));
    console->lines()->add(new ustring("Press <Ctrl>+<S> to save changes"));
    console->image(imStone1);
    console->imageAlign(iaMosaic);
    Edit* editmain = new Edit(main->client().w(), main->client().h() - 100, dir, console);
    editmain->disableResizeT(true);
    edit = editmain;
    VGroup* find = new VGroup(350, bottom->client().h(), RGBAColor(230, 255, 255));
    find->image(imStone2);
    find->imageAlign(iaMosaic);
    vf = find;
    LineEdit* textFind = new LineEdit(250, "", RGBAColor(255, 255, 255));
    textFind->color(defDisableGroundColor);
    textFind->activeGroundColor(White);
    textFind->name("find");
    LineEdit* textReplace = new LineEdit(250, "", RGBAColor(255, 255, 255));
    textReplace->color(defDisableGroundColor);
    textReplace->activeGroundColor(White);
    tfind = textFind;
    trepl = textReplace;
    Button* buttonFind = new ButtonM(imFind, "Find", onFindClick);
    Button* buttonReplace = new ButtonM(imReplace, "Replace", onReplaceClick);
    Button* buttonReplaceAll = new ButtonM(imReplaceAll, "Replace all", onReplaceAllClick);
    HButtonGroup* buttons = new HButtonGroup;
    buttons->activeCircle(true);
    buttons->add(buttonFind);
    buttons->add(buttonReplace);
    buttons->add(buttonReplaceAll);
    CheckText* caseSensitive = new CheckText("Case sensitive", false, true);
    cs = caseSensitive;
    CheckText* regular = new CheckText("Regular expressions", false, true);
    rs = regular;

    find->alignClient(false);
    find->interval(3);
    find->disableScroll(false);

    find->add(textFind);
    find->add(textReplace);
    find->add(caseSensitive);
    find->add(regular);
    find->add(buttons);

    find->borderStyle(bsConcave);
    editmain->borderStyle(bsConcave);
    console->borderStyle(bsConcave);
    console->readOnly(true);
    console->disableCursor(true);

    bottom->add(console);
    bottom->add(find);

    VButtonGroup* menufile = new VButtonGroup(RGBAColor(230, 230, 255));
    VButtonGroup* menuopt = new VButtonGroup(RGBAColor(230, 230, 255));

    MenuItem* mo1 = new MenuItem(imFind, "First");
    MenuItem* mo2 = new MenuItem(imStone, "Second");
    MenuItem* mo3 = new MenuItem(nullptr, "Fird");

    mo1->name("opt1");
    mo2->name("opt2");
    mo3->name("opt3");

    mo1->color(RGBAColor(200, 200, 200));
    mo2->color(RGBAColor(200, 200, 200));
    mo3->color(RGBAColor(200, 200, 200));

    menuopt->add(mo1);
    menuopt->add(mo2);
    menuopt->add(mo3);
    menuopt->borderStyle(bsConvex);
    menuopt->name("menu opt");

    MenuItem* mi1 = new MenuItem(nullptr, "Exit program", onExit, Transp);
    //MenuItem* mi2 = new MenuItem(nullptr, "Menu 2");
    //MenuItem* mi3 = new MenuItem(nullptr, "Menu 3", nullptr, Transp, menuopt);

    mi1->name("Exit");
    //mi2->name("second");
    //mi3->name("third");

    menufile->add(mi1);
    //menufile->add(mi2);
    //menufile->add(mi3);
    menufile->borderStyle(bsConvex);
    menufile->name("menu file");

    HButtonGroup* mainmenu = new HButtonGroup(LightGray);
    mainmenu->interval(20);
    mainmenu->add(new MenuItem(nullptr, "File", nullptr, Transp, menufile));
    //mainmenu->add(new MenuItem(nullptr, "Options", nullptr, Transp, menuopt));
    mainmenu->name("main menu");

    main->add(mainmenu);
    main->add(editmain);
    main->add(bottom);

    LineEditList* btn = new LineEditList(-1, mo1, White, menuopt);
    btn->setAutoRect();
    btn->moveRect({ 100, 0 });
    editmain->add(btn);
    main->reAlign();

    editmain->active(true);

    //saveClassToFile<View*>(rootPath + "main1.json", main);
    //bool res = loadClassFromFile<View*>(main, rootPath + "main1.json");
    //window.active(nullptr);
    //window.event().oper.object = nullptr;
    //window.event().oper.pointPosition = ppNone;
    //window.event().mouseObject = nullptr;
    //window.main(main);

    // ============================================================
    // ГЛАВНЫЙ ЦИКЛ
    // ============================================================
    //GLFWimage images[1];
    //ustring iconPath = rootPath + "Res\\Icon.png";
    //images[0].pixels = stbi_load(iconPath.utf8().c_str(), &images[0].width, &images[0].height, 0, 4); // 4 канала (RGBA)
    //if (images[0].pixels) 
    //{
    //    glfwSetWindowIcon(window.window(), 1, images);
    //    stbi_image_free(images[0].pixels);
    //}

    set_glfw_icon_from_resource(window.window(), mainIcon);

    auto lastFrameTime = std::chrono::steady_clock::now();
    while (!window.shouldClose() && !glfwGetWindowAttrib(window.window(), GLFW_ICONIFIED))
    {
        if (flOnExit) break;

        // 1. ОПРОС СОБЫТИЙ - ВЫСОКИЙ ПРИОРИТЕТ
        glfwPollEvents();

        // 2. ОБРАБОТКА ВСЕХ НАКОПЛЕННЫХ СОБЫТИЙ
        window.processAllEvents();

        // 3. ОБРАБОТКА TICK-ОВ (60 Гц)
        window.processTicks();

        // 4. ПРОВЕРКА МИГАНИЯ КУРСОРА
        if (window.shouldBlinkCursor())
        {
            // Принудительная перерисовка при изменении видимости курсора
            window.draw();
            window.swapBuffers();
            lastFrameTime = std::chrono::steady_clock::now();
            continue;
        }

        // 5. АДАПТИВНАЯ ОТРИСОВКА
        auto now = std::chrono::steady_clock::now();
        auto timeSinceLastFrame = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastFrameTime);

        // Если пришло время рисовать (с учетом адаптивного бюджета)
        if (window.timer().shouldDraw())
        {
            auto drawStart = std::chrono::steady_clock::now();

            // Отрисовка кадра
            window.draw();
            window.swapBuffers();

            auto drawEnd = std::chrono::steady_clock::now();
            auto drawTime = std::chrono::duration_cast<std::chrono::milliseconds>(drawEnd - drawStart);

            // Адаптируем бюджет времени на отрисовку
            bool completedInTime = drawTime <= window.timer().getDrawBudget();
            window.timer().frameDrawn(completedInTime);

            lastFrameTime = drawEnd;
        }
        else
        {
            // Если рано рисовать - даем процессору отдохнуть
            // Но не слишком долго, чтобы не пропускать события
            auto sleepTime = window.timer().getDrawBudget() - timeSinceLastFrame;
            if (sleepTime.count() > 0)
            {
                // Спим не больше 1ms за раз, чтобы быстро реагировать на события
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
    }

    saveClassToFile<ustring>(rootPath + "main.json", getDir());
    return 0;
}

#endif
