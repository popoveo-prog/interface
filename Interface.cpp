#pragma once

#define NOMINMAX
#define GLFW_EXPOSE_NATIVE_WIN32  // <-- ЭТО ВАЖНО!
#define GLFW_NATIVE_INCLUDE_NONE  // Чтобы не подключать лишнее

#include <windows.h>
#include "glad.c"
#include "glad.h"
#include "glfw3.h"
#include "glfw3native.h"
#include <chrono>
#include <thread>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <psapi.h>
#include "resource.h"
#include "Clipboard.hpp"
#include "Tools.hpp"
#include "Scaner.hpp"
#include "Value.hpp"
#include "ImageData.cpp"

#pragma comment(linker, "/NODEFAULTLIB:MSVCRT")

RGBAColor Transp(0, 0, 0, 0);
RGBAColor White(255, 255, 255, 255);
RGBAColor Black(0, 0, 0, 255);
RGBAColor Green(0, 255, 0, 255);
RGBAColor Red(255, 0, 0, 255);
RGBAColor Blue(0, 0, 255, 255);
RGBAColor LightGray(200, 200, 200, 255);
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
    float mouseXP = 0;
    float mouseYP = 0;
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
    int operButton = 0;
    View* oldRoot = nullptr;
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
    PROPD(Vector2F, pos, Z_V2F);
    PROPD(Vector2F, size, Z_V2F);
    PROPD(bool, modal, false);
public:
    virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override
    {
        saveVector2F(buffer, tab, "pos", _pos);
        saveVector2F(buffer, tab, "size", _size);
        saveBool(buffer, tab, "modal", _modal);
    }
    virtual bool loadFields(JSONData* data, LS2Array* classes) override
    {
        if (!loadVector2F(_pos, data, "pos")) return false;
        if (!loadVector2F(_size, data, "size")) return false;
        if (!loadBool(_modal, data, "modal")) return false;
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
    PROPD(bool, modal, false);
    PROPD(bool, preventClose, true)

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
    View* _active = nullptr;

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

    void active(View* active) { _active = active; }
    View* active() { return _active; }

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
        ps->modal(modal());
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
        modal(ps->modal());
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

    glfwSetWindowCloseCallback(_window, [](GLFWwindow* window)
        {
            GLWindow* self = static_cast<GLWindow*>(glfwGetWindowUserPointer(window));
            if (self && self->preventClose())
            {
                // Запрещаем закрытие - сбрасываем флаг
                glfwSetWindowShouldClose(window, GLFW_FALSE);

                // Здесь можно вызвать ваш диалог подтверждения
                // Например, показать YesNoCancel диалог
                if (self->main())
                {
                    // Ваш код для показа диалога
                    // Например: показать диалог "Сохранить изменения?"
                }
            }
        });

    glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int width, int height)
        {
            GLWindow* self = static_cast<GLWindow*>(glfwGetWindowUserPointer(window));
            if (self) self->handleResize((float)width, (float)height);
        });
}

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

Vector2F minView(4, 4);
Vector2F VF5(5.0f, 5.0f);
float DC = 10;
float DCBorder = 5;

//This is not working:
//ustring fontPath(rootPath + "Res\\DejaVuSansMono.ttf", true);
//Arround the MS VS Bug:
ustring fontPath;
bool initFontPath()
{
    fontPath = rootPath + "Res\\DejaVuSansMono.ttf";
    fontPath.global(true);
    return true;
} 
bool isFontPathInit = initFontPath();

enum ColorsStyles
{
    clBackGround,
    clLightBorder,
    clDarkBorder,
    clFont,
    clActiveGround,
    clDisableGround,
    clEOLn,
    clComment,
    clString,
    clNumber,
    clIdent,
    clRusIdent,
    clOper,
    clUnknown,
    clScroll,
    clBGGrad0,
    clBGGrad1,
    clBGGrad2,
    clBGGrad3,
    clGrid,
    clEnd,
};

BEGIN(Style, public Linked);
protected:
    RGBAColor _colors[clEnd];
public:
    PROPL(ustring*, fontName);
    PROP(int, fontStyle);
    PROP(int, fontSize);

    Style(RGBAColor BGColor = White, bool global = false) : Linked(global)
    {
        _fontName = &fontPath;
        _fontStyle = FontStyle::Normal;
        _fontSize = 12;

        _colors[clBackGround] = BGColor;
        _colors[clLightBorder] = RGBAColor(200, 200, 200, 255);
        _colors[clDarkBorder] = RGBAColor(128, 128, 128, 255);
        _colors[clFont] = RGBAColor(0, 0, 0, 255);
        _colors[clActiveGround] = RGBAColor(150, 180, 205, 150);
        _colors[clDisableGround] = RGBAColor(200, 200, 200, 255);
        _colors[clEOLn] = RGBAColor(200, 255, 200, 255);
        _colors[clComment] = RGBAColor(200, 200, 100, 255);
        _colors[clString] = RGBAColor(0, 100, 0, 255);
        _colors[clNumber] = RGBAColor(100, 100, 200, 255);
        _colors[clIdent] = RGBAColor(0, 0, 0, 255);
        _colors[clRusIdent] = RGBAColor(0, 0, 100, 255);
        _colors[clOper] = RGBAColor(200, 100, 100, 255);
        _colors[clUnknown] = RGBAColor(200, 100, 200, 255);
        _colors[clScroll] = RGBAColor(128, 200, 255, 180);
        _colors[clBGGrad0] = BGColor;
        _colors[clBGGrad1] = BGColor;
        _colors[clBGGrad2] = BGColor;
        _colors[clBGGrad3] = BGColor;
        _colors[clGrid] = RGBAColor(200, 200, 200);
    }

    Style(RGBAColor c0, RGBAColor c1, bool global = false) : Linked(global)
    {
        _fontName = &fontPath;
        _fontStyle = FontStyle::Normal;
        _fontSize = 12;

        _colors[clBackGround] = White;
        _colors[clLightBorder] = RGBAColor(200, 200, 200, 255);
        _colors[clDarkBorder] = RGBAColor(128, 128, 128, 255);
        _colors[clFont] = RGBAColor(0, 0, 0, 255);
        _colors[clActiveGround] = RGBAColor(150, 180, 205, 150);
        _colors[clDisableGround] = RGBAColor(200, 200, 200, 255);
        _colors[clEOLn] = RGBAColor(200, 255, 200, 255);
        _colors[clComment] = RGBAColor(200, 200, 100, 255);
        _colors[clString] = RGBAColor(0, 100, 0, 255);
        _colors[clNumber] = RGBAColor(100, 100, 200, 255);
        _colors[clIdent] = RGBAColor(0, 0, 0, 255);
        _colors[clRusIdent] = RGBAColor(0, 0, 100, 255);
        _colors[clOper] = RGBAColor(200, 100, 100, 255);
        _colors[clUnknown] = RGBAColor(200, 100, 200, 255);
        _colors[clScroll] = RGBAColor(128, 200, 255, 180);
        _colors[clBGGrad0] = c0;
        _colors[clBGGrad1] = c0;
        _colors[clBGGrad2] = c1;
        _colors[clBGGrad3] = c1;
        _colors[clGrid] = RGBAColor(200, 200, 200);
    }

    Style(const Style& style, bool global = false) : Linked(global)
    {
        _fontName = nullptr;
        copyFields(&style);
    }

    virtual ~Style() { tagFree(_fontName); }

    RGBAColor& color(ColorsStyles cl) { return _colors[cl]; }
    void color(ColorsStyles cl, RGBAColor color) { _colors[cl] = color; }
    RGBAColor* grad() { return &_colors[clBGGrad0]; }

    Style* clone() const { return new Style(*this); }
    virtual void copyFields(const void* ptr) override;
    virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
    virtual bool loadFields(JSONData* data, LS2Array* classes) override;
END(Style)

Style defStyle(White, true);
Style grayStyle(Gray, true);
Style transpStyle(Transp, true);
Style gradStyle(RGBAColor(240, 255, 240), RGBAColor(240, 240, 255), true);
Style darkGradStyle(RGBAColor(180, 160, 160), RGBAColor(160, 160, 180), true);
Style grayGradStyle(RGBAColor(180, 180, 180), RGBAColor(255, 255, 255), true);
Style menuGradStyle(RGBAColor(190, 190, 180), RGBAColor(240, 255, 255), true);
Style scrollGradStyle(RGBAColor(50, 50, 100, 100), RGBAColor(230, 235, 255, 100), true);

void Style::copyFields(const void* ptr)
{
    Style* style = (Style*)ptr;
    if (ptr == nullptr) style = &defStyle;

    tagSet(&_fontName, style->_fontName);
    _fontStyle = style->_fontStyle;
    _fontSize = style->_fontSize;

    for (int i = 0; i < clEnd; i++) _colors[i] = style->_colors[i];
}

void Style::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
    saveClass<ustring*>(buffer, tab, "fontName", _fontName, classes);
    saveInt(buffer, tab, "fontStyle", _fontStyle);
    saveInt(buffer, tab, "fontSize", _fontSize);

    buffer += sEOLn;
    buffer += sTab * tab;
    buffer += ustring("\"colors\":");
    saveAB(buffer, tab);
    for (int i = 0; i < clEnd; i++) saveRGB(buffer, tab + 1, nullptr, _colors[i]);
    saveAE(buffer, tab);
    buffer += ",";
}

bool Style::loadFields(JSONData* data, LS2Array* classes)
{
    ustring* fn;
    if (!loadClass<ustring*>(fn, data, "fontName", classes)) return false;
    tagSet(&_fontName, fn);
    if (!loadInt(_fontStyle, data, "fontStyle")) return false;
    if (!loadInt(_fontSize, data, "fontSize")) return false;

    JSONField* fObj = data->at("colors");
    if (!fObj) return false;
    if (fObj->value.type != tArray || fObj->value.count != clEnd) return false;
    JSONValue* a = fObj->value.array;
    for (int i = 0; i < clEnd; i++)
    {
        JSONValue* v = &(a[i]);
        if (v->type != tDouble) return false;
        _colors[i].init((Uint32)(v->number + (v->number >= 0 ? 0.1 : -0.1)));
    }
    return true;
}

RectF oneRect(1.0f, 1.0f, 1.0f, 1.0f);
RectF zeroRect(0.0f, 0.0f, 0.0f, 0.0f);

#define VIEW Array<View*, true, true, true, true, true, true>
#define VIEW_ARRAY Array<View*, false, false, false, false, false, false>

BEGIN(ViewArray, public VIEW_ARRAY)
public:
    CONSTR(ViewArray, Array)
END(ViewArray)

using EventPtr = void(*)(View*);
#define IFEVENT(EventName)\
if (window.modal() && !inModal()) return;\
if (!EventName##Event()) EventName##Internal(); else { EventName##Event()(this); if (!event().handled) EventName##Internal(); }

#define IFEVENTNOMODAL(EventName)\
if (!EventName##Event()) EventName##Internal(); else { EventName##Event()(this); if (!event().handled) EventName##Internal(); }

class GroupFind;

BEGIN2(View, public VIEW, public DataValue)
protected:
    RectF _rect;
    Vector2F _parall;
    BitArray _flags;
    BorderStyle _borderStyle = bsNone;
    Align _vAlign = alTop;
    Align _hAlign = alLeft;
    Style* _style = nullptr;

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
    //13 alignInverse
    //14 alignHorizCenter
    //15 alignVertCenter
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
    FPROP(canDeleteInGroup, 64)
    FPROP(canInsertInGroup, 65)
    FPROP(showTesseract, 66)
    FPROP(vertGrad, 67)
    FPROP(editGrid, 68)
    FPROP(showSystemFiles, 69)
    FPROP(modal, 70)

    PROPD(int, cellId, 0)
    PROPD(RectF, margin, oneRect)
    VPROPLD(ImageData*, image, nullptr)
    PROPD(float, threshold, 0.1F)
    PROPD(unsigned char, alpha, 255)
    PROPD(RGBAColor, colorKey, 0)
    PROPD(ImageAlign, imageAlign, iaNone)
    PROPD(Uint32, anchors, anLeft | anTop)
    PROPD(float, interval, 0.0f)

    PROPD(float, shadowIntensity, 0.3F)
    PROPD(Vector2F, shadowOffset, VF5)

    PROP(Vector2I, selStart)
    PROP(Vector2I, selEnd)

    VPROPLD(View*, item, nullptr);
    VPROPLD(View*, context, nullptr);
    VPROPLD(View*, console, nullptr);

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
    void init();
    View(const RectF& rect = ERectF) : _rect(rect) { init(); }
    View(float x0, float y0, float x1, float y1) : _rect(x0, y0, x1, y1) { init(); }
    virtual void beforeDestruction();
    virtual ~View();

    bool container() const { return _flags.get(1); }
    void container(bool container) { _flags.set(1, container); align(); }
    bool alignHoriz() const { return _flags.get(2); }
    void alignHoriz(bool alignHoriz) { _flags.set(2, alignHoriz); align(); }
    bool alignClient() const { return _flags.get(3); }
    void alignClient(bool alignClient) { _flags.set(3, alignClient); align(); }
    bool alignMin() const { return _flags.get(4); }
    void alignMin(bool alignMin) { _flags.set(4, alignMin); View* r = root(); if (r) r->align(); }
    bool alignProp() const { return _flags.get(6); }
    void alignProp(bool alignProp) { _flags.set(6, alignProp); align(); }
    bool alignInverse() const { return _flags.get(13); }
    void alignInverse(bool alignInverse) { _flags.set(13, alignInverse); align(); }
    bool alignHorizCenter() const { return _flags.get(14); }
    void alignHorizCenter(bool alignHorizCenter) { _flags.set(14, alignHorizCenter); align(); }
    bool alignVertCenter() const { return _flags.get(15); }
    void alignVertCenter(bool alignVertCenter) { _flags.set(15, alignVertCenter); align(); }
    bool disableAlign() const { return _flags.get(8); }
    void disableAlign(bool disableAlign) { _flags.set(8, disableAlign); View* r = root(); if (r) r->align(); }
    bool alignUnvisible() const { return _flags.get(10); }
    void alignUnvisible(bool alignUnvisible) { _flags.set(10, alignUnvisible); View* r = root(); if (r) r->align(); }
    bool alignBorder() const { return _flags.get(12); }
    void alignBorder(bool alignBorder) { _flags.set(12, alignBorder); View* r = root(); if (r) r->align(); }

    bool cellMode() const { return _flags.get(5); }
    void cellMode(bool cellMode) { _flags.set(5, cellMode); if (cellMode) inEdit(false); else inEdit(true); }
    bool editView() const { return _flags.get(9); }
    void editView(bool editView) { _flags.set(9, editView); if (editView) scrollTo(); }
    bool inEdit() { return _flags.get(11); }
    void inEdit(bool inEdit) { _flags.set(11, inEdit); }
    bool canEvent() const { return visible() && enabled() && rect(); }
    bool focusable() const { return !disableFocus() && canEvent(); }

    void table(bool table, DataTag* value, int cellId = -1);
    bool table() const { return _flags.get(7); }
    View* tableColumn() const { View* r = root(); return r && r->table() ? r : nullptr; }
    View* tableCell() const { View* r = root(), * r2 = r ? r->root() : nullptr; return r2 && r2->table() ? r2 : nullptr; }
    View* tableFind() const { View* v = const_cast<View*>(this); while (v && !v->table()) v = v->root(); return v; }
    View* tableColumnFind() const { View* v = const_cast<View*>(this); while (v->root() && !(v = v->root())->table()); return v; }
    View* tableCellFind() const;
    View* tableColumnFind(int i) const { View* v = tableFind(); return v ? v->at(i) : nullptr; }
    View* tableCellFind(int row, int column) const { View* v = tableColumnFind(column); return v ? v->at(row) : nullptr; }

    virtual Style* style() const { return _style ? _style : &defStyle; }
    virtual void style(Style* style) { tagSet(&_style, style); }

    bool inAlign();
    void inAlign(bool inAlign);
    Align vAlign() { return _vAlign; }
    Align hAlign() { return _hAlign; }
    void vAlign(Align vAlign) { _vAlign = vAlign; if (editView()) scrollTo(); }
    void hAlign(Align hAlign) { _hAlign = hAlign; if (editView()) scrollTo(); }
    void alignContainer(Align alContainer, Align alBorder, bool alProp = false);
    BorderStyle borderStyle() { return _borderStyle; }
    void borderStyle(BorderStyle borderStyle) { _borderStyle = borderStyle; }
    virtual Vector2F minSize() const { return minView; }
    virtual Vector2F parall() const { return _parall; }
    virtual Vector2F curPar() const;
    virtual void correctParallX();
    virtual void parall(const Vector2F& v);
    virtual void parallX(float v) { if (!disableParallX() && _parall.x != v) { _parall.x = v; correctParallX(); } }
    virtual void parallY(float v) { if (!disableParallY()) _parall.y = v; }
    virtual float parallX() const { return _parall.x; }
    virtual float parallY() const { return _parall.y; }
    Vector2F offs() const;
    virtual void rect(const RectF& rect);
    virtual RectF rect() const { return _rect; }
    View* root2() { return root() ? root()->root() : nullptr; }
    virtual RectF client() const { return rect().inSet(margin()); }
    virtual void client(RectF client) { rect(client.inSet(-margin())); }
    void rect(float x0, float y0, float x1, float y1) { rect(RectF(x0, y0, x1, y1)); }
    void rect(Vector2F a, Vector2F b) { rect(RectF(a, b)); }
    void moveRect(Vector2F p) { Vector2F dxy = rect().dxy(); rect(p, p + dxy); }
    virtual float serviceSize() { return DC; }
    virtual RectF leftServiceRect(float dC = DC);
    virtual RectF rightServiceRect(float dC = DC);
    virtual RectF topServiceRect(float dC = DC);
    virtual RectF bottomServiceRect(float dC = DC);

    virtual void add(View* v) { VIEW::add(v); if (container()) align(); }
    virtual void remove(View* v) { VIEW::remove(v); if (container()) align(); }
    virtual void remove(int i, int count) { VIEW::remove(i, count); if (container()) align(); }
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

    void setShadow(float intensity, const Vector2F& shadowOffset) { _shadowIntensity = intensity; _shadowOffset = shadowOffset; }
    bool active() const { return _flags.get(0); }
    View* getFirst() const;
    View* getService() const;
    static void analizeActive(View* curr, View* oldActive, const ViewArray& oldArray, const ViewArray& newArray);
    static void createOldActive(ViewArray& oldArray);
    static void createNewActive(View* curr, ViewArray& newArray, bool dir);
    void active(bool active, bool dir = true);
    View* main() const;

    bool inRect(const Vector2F& v) const { return grect().in(v); }
    bool inClient(const Vector2F& v) const { return client().in(v); }
    bool inRect(float x, float y) const { return inRect(Vector2F(x, y)); }
    bool inClient(float x, float y) const { return inClient(Vector2F(x, y)); }
    bool isVisible(const Vector2F& p, View* v, bool inGroup = true) const;
    View* pointIn(const Vector2F& p, View* exclude, bool onlyGroup) const;
    virtual PointPositionResult pointPositionOut(const Vector2F& p, float dc = DCBorder) const { return main()->pointPositionOutInternal(p, dc, main()->client()); }
    virtual PointPositionResult pointPositionIn(const Vector2F& p, float dc = DCBorder, bool inClient = true) const { return main()->pointPositionInInternal(p, dc, main()->client(), inClient); }
    virtual void setInvisibleTempWindows(View* exclude) const;
    virtual View* cellEdit() const;

    virtual void align();
    virtual Vector2F autoSize() const;
    virtual RectF autoRect() const;
    virtual void setAutoRect();
    virtual void reCalcRects(bool recalcAll);
    virtual void reAlign();

    virtual void setAnchors(const RectF& oldRect);
    virtual ViewArray drawArray() const;
    virtual ViewArray eventArray() const;
    virtual void changeRootByIndex(View* newRoot, int index = -1);
    virtual void changeRoot(View* newRoot, Vector2F p = -1);
    virtual int activeIndex();
    virtual View* activeNext(int from = -1, int dc = 1, bool dir = true);
    virtual View* activeNextString(int dc = 1, bool dir = true);

    View* pointInInternal(const Vector2F& p, View* exclude, const RectF& client) const;
    virtual void correctPointPositionOut(PointPosition& pp) const;
    virtual void correctPointPositionIn(PointPosition& pp) const;
    virtual PointPositionResult pointPositionOutInternal(const Vector2F& p, float dc, const RectF& client) const;
    virtual PointPositionResult pointPositionInInternal(const Vector2F& p, float dc, const RectF& client, bool inClient) const;
    virtual void correctViewHieractly();
    virtual void correctView(RectF c);
    virtual void beforeRemove();
    virtual void disableGroupAll(bool dg);
    virtual View* getContext();
    virtual void zeroMargin() { margin(zeroRect); borderStyle(bsNone); }
    virtual bool inModal() { View* r = this; while (r) { if (r->modal()) return true; r = r->root(); } return false; }

    virtual void textReplaceAll(ustring find, const ustring& repl, bool fcs, bool frs);
    virtual void textReplace(ustring& find, const ustring& repl, bool fcs, bool frs);
    virtual void textFind(ustring find, bool fcs, bool frs);
    virtual GroupFind* groupFind();
    virtual void textReplaceAll();
    virtual void textReplace();
    virtual void textFind();

public:
    virtual void drawShadow();
    virtual void drawBackground();
    virtual void drawBorder();
    virtual void drawText();
    virtual void drawBefore() {}
    virtual void drawAfter();
    virtual void draw(const RectF& parentClip);
    virtual void draw() { draw(main()->rect()); }
    virtual void drawTesseract(RectF gclient);
    virtual void drawGradient(RectF c, RGBAColor c0, RGBAColor c1, bool vertGrad);

public:
    void drawImage(ImageData* imageData, float x, float y, ImageAlign align, unsigned char alpha = 255, RGBAColor colorKey = 0, float threshold = 0.1f, RectF clientArea = ERectF) const;
    void drawImage(ImageData* image, Vector2F pos, ImageAlign align = iaScale, unsigned char alpha = 255, RGBAColor colorKey = 0, float threshold = 0.1f, RectF clientArea = ERectF) const { drawImage(image, pos.x, pos.y, align, alpha, colorKey, threshold, clientArea); }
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
    virtual void onTick() { IFEVENTNOMODAL(onTick) }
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
    virtual void onOperEndInternal();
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
    virtual void alignTableSync(float size, int row);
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
    virtual void aKey();
    virtual void leftKey();
    virtual void rightKey();
    virtual void upKey();
    virtual void downKey();
    virtual void pageUpKey();
    virtual void pageDownKey();
    virtual void homeKey();
    virtual void endKey();
    virtual void delSelected();
    virtual void insSelected();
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

void View::drawTesseract(RectF rect)
{
    // === СОХРАНЯЕМ СОСТОЯНИЕ ===
    // Сохраняем текущие настройки
    rect += grect().a;

    GLboolean blendEnabled = glIsEnabled(GL_BLEND);
    GLint lineWidth, pointSize;
    GLfloat currentColor[4];

    glGetIntegerv(GL_LINE_WIDTH, &lineWidth);
    glGetIntegerv(GL_POINT_SIZE, &pointSize);
    glGetFloatv(GL_CURRENT_COLOR, currentColor);

    // Получаем область рисования
    float cx = (rect.x0 + rect.x1) * 0.5f;
    float cy = (rect.y0 + rect.y1) * 0.5f;

    // Размеры области
    float width = rect.x1 - rect.x0;
    float height = rect.y1 - rect.y0;

    // Берём меньшую сторону, но с отступами 10%
    float size = fmin(width, height) * 0.98f;  // 90% от меньшей стороны
    float scale = size;

    // === ВЕРШИНЫ ТЕССЕРАКТА ===
    struct Vec4 { float x, y, z, w; };
    Vec4 vertices[16];
    int idx = 0;
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            for (int k = -1; k <= 1; k += 2)
                for (int l = -1; l <= 1; l += 2)
                    vertices[idx++] = { (float)i, (float)j, (float)k, (float)l };

    // === РЁБРА ===
    struct Edge { int a, b; };
    Edge edges[32];
    int eidx = 0;
    for (int i = 0; i < 16; i++) {
        for (int j = i + 1; j < 16; j++) {
            int diff = 0;
            if (vertices[i].x != vertices[j].x) diff++;
            if (vertices[i].y != vertices[j].y) diff++;
            if (vertices[i].z != vertices[j].z) diff++;
            if (vertices[i].w != vertices[j].w) diff++;
            if (diff == 1) edges[eidx++] = { i, j };
        }
    }

    // === ВРАЩЕНИЕ В 4D ===
    static float angle = 0.0f;
    angle += 0.01f;

    float cosA = cosf(angle);
    float sinA = sinf(angle);
    float cosB = cosf(angle * 0.7f);
    float sinB = sinf(angle * 0.7f);

    Vec4 rotated[16];
    for (int i = 0; i < 16; i++) {
        float x = vertices[i].x;
        float y = vertices[i].y;
        float z = vertices[i].z;
        float w = vertices[i].w;

        rotated[i].x = x * cosA - w * sinA;
        rotated[i].w = x * sinA + w * cosA;
        rotated[i].y = y * cosB - z * sinB;
        rotated[i].z = y * sinB + z * cosB;
    }

    // === ПРОЕКЦИЯ 4D → 3D ===
    struct Vec3 { float x, y, z; };
    Vec3 projected3D[16];
    float viewerW = 3.0f;
    for (int i = 0; i < 16; i++) {
        float factor = 1.0f / (viewerW - rotated[i].w);
        projected3D[i].x = rotated[i].x * factor * 2.0f;
        projected3D[i].y = rotated[i].y * factor * 2.0f;
        projected3D[i].z = rotated[i].z * factor * 2.0f;
    }

    // === ПРОЕКЦИЯ 3D → 2D ===
    struct Vec2 { float x, y; };
    Vec2 projected2D[16];
    float viewerZ = 4.0f;
    for (int i = 0; i < 16; i++) {
        float factor = 1.0f / (viewerZ - projected3D[i].z);
        projected2D[i].x = cx + projected3D[i].x * factor * scale;
        projected2D[i].y = cy - projected3D[i].y * factor * scale;
    }

    // === РИСУЕМ ТЕССЕРАКТ ===
    // Включаем только то, что нам нужно
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.5f);

    glBegin(GL_LINES);
    for (int e = 0; e < 32; e++) {
        int i = edges[e].a;
        int j = edges[e].b;

        float depth = (projected3D[i].z + projected3D[j].z) * 0.5f;
        float t = (depth + 2.0f) / 4.0f;
        t = fmaxf(0.0f, fminf(1.0f, t));

        float r, g, b;
        if (t < 0.25f) {
            r = 0.0f; g = t * 4.0f; b = 1.0f;
        }
        else if (t < 0.5f) {
            r = 0.0f; g = 1.0f; b = 1.0f - (t - 0.25f) * 4.0f;
        }
        else if (t < 0.75f) {
            r = (t - 0.5f) * 4.0f; g = 1.0f; b = 0.0f;
        }
        else {
            r = 1.0f; g = 1.0f - (t - 0.75f) * 4.0f; b = 0.0f;
        }

        glColor4f(r, g, b, 0.8f);
        glVertex2f(projected2D[i].x, projected2D[i].y);
        glVertex2f(projected2D[j].x, projected2D[j].y);
    }
    glEnd();

    // Рисуем вершины
    glPointSize(1.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 16; i++) {
        float depth = projected3D[i].z;
        float t = (depth + 2.0f) / 4.0f;
        t = fmaxf(0.0f, fminf(1.0f, t));

        glColor4f(1.0f, 1.0f, 1.0f, 0.3f + 0.7f * t);
        glVertex2f(projected2D[i].x, projected2D[i].y);
    }
    glEnd();

    // === ВОССТАНАВЛИВАЕМ СОСТОЯНИЕ ===
    // Возвращаем всё как было
    if (!blendEnabled) {
        glDisable(GL_BLEND);
    }
    glLineWidth((GLfloat)lineWidth);
    glPointSize((GLfloat)pointSize);
    glColor4fv(currentColor);  // восстанавливаем цвет

    // Сбрасываем активную текстуру, если была (частая причина черного цвета)
    glDisable(GL_TEXTURE_2D);

}
void View::init()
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
    disableCorrectView(false);
}

void View::beforeDestruction()
{
    Event& e = event();
    if (e.oper.object == this)
    {
        e.oper.object = nullptr;
        e.oper.pointPosition = ppNone;
    }
    if (window.prevActive() == this) window.prevActive(nullptr);
    if (active())
    {
        ViewArray oldArray;
        createOldActive(oldArray);
        for (int i = oldArray.count() - 1; i >= 0; i--)
        {
            View* v = oldArray.at(i);
            if (v->active())
            {
                if (v->focusable()) v->onLeave();
                v->_flags.set(0, false);
            }
        }
    }
    if (e.mouseObject == this)
    {
        onMouseLeave();
        e.mouseObject = nullptr;
    }
}

View::~View()
{
    beforeDestruction();
    tagFree(_style);
    tagFree(_image);
    tagFree(_context);
}

View* View::tableCellFind() const
{
    View* v = const_cast<View*>(this);
    while (true)
    {
        View* r = v->root();
        if (!r) break;
        View* r2 = r->root();
        if (!r2) break;
        if (r2->table()) return v;
        v = r;
    }
    return nullptr;
}

void View::alignContainer(Align alContainer, Align alBorder, bool alProp)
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
    View* r = root();
    align();
    if (r) r->align();
}

Vector2F View::curPar() const
{
    View* r = root();
    if (!r) return Vector2F();
    Vector2F p = r->parall();
    return Vector2F(disableCurParX() ? 0 : p.x, disableCurParY() ? 0 : p.y);
}

void View::correctParallX()
{
    View* r = root();
    float x = _parall.x;
    if (r && r->table())
    {
        for (int i = 0, c = r->count(); i < c; i++)
        {
            View* v = r->at(i);
            if (v != this && !v->disableParallX() && !v->service()) v->_parall.x = x;
        }
    }
}

void View::parall(const Vector2F& v)
{
    if (!disableParallX() && _parall.x != v.x) { _parall.x = v.x; correctParallX(); }
    if (!disableParallY()) _parall.y = v.y;
}

Vector2F View::offs() const
{
    View* r = (View*)root(), * x = (View*)this;
    Vector2F res;
    while (r) { res += r->rect().a + x->curPar(); x = r; r = r->root(); }
    return res;
}

void View::rect(const RectF& rect)
{
    RectF oldRect = this->rect();
    RectF newRect = rect;
    Vector2F minSize = this->minSize();
    if (newRect.w() < minSize.x) newRect.w(minSize.x);
    if (newRect.h() < minSize.y) newRect.h(minSize.y);
    _rect = newRect;
    setAnchors(oldRect);
    align();
    if (!inAlign() && this->rect().isResize(oldRect) && !service())
    {
        inAlign(true);
        View* r = root();
        if (r)
        {
            View* r2 = r->root();
            if (r2 && r2->table()) r2->alignTableSync(_rect.w(), index());
        }
        inAlign(false);
    }
}

RectF View::leftServiceRect(float dC)
{
    RectF r = client();
    RectF res = RectF(r.x0, r.y0, r.x0 + dC - 1, r.y1);
    return res -= rect().a;
}

RectF View::rightServiceRect(float dC)
{
    RectF r = client();
    RectF res = RectF(r.x1 - dC + 1, r.y0, r.x1, r.y1);
    return res -= rect().a;
}

RectF View::topServiceRect(float dC)
{
    RectF r = client();
    RectF res = RectF(r.x0, r.y0, r.x1, r.y0 + dC - 1);
    return res -= rect().a;
}

RectF View::bottomServiceRect(float dC)
{
    RectF r = client();
    RectF res = RectF(r.x0, r.y1 - dC + 1, r.x1, r.y1);
    return res -= rect().a;
}

bool View::isVisible(const Vector2F& p, View* v, bool inGroup) const
{
    View* f = main()->pointInInternal(p, nullptr, main()->client());
    if (!inGroup) return f == v;
    View* r = f;
    while (r)
    {
        if (r == v) return true;
        r = r->root();
    }
    return false;
}

View* View::pointIn(const Vector2F& p, View* exclude, bool onlyGroup) const
{
    View* v = main()->pointInInternal(p, exclude, main()->client());
    if (onlyGroup) while (v && v->disableGroup()) v = v->root();
    return v;
}

View* View::cellEdit() const
{
    if (editView() && !readOnly()) return const_cast<View*>(this);
    for (int i = 0, c = count(); i < c; i++)
    {
        View* v = at(i);
        if (!v->canEvent()) continue;
        v = v->cellEdit();
        if (v) return v;
    }
    return nullptr;
}

void View::onOperEndInternal()
{
    Event& e = event();
    PointPosition pp = e.oper.pointPosition;
    if (e.oper.object && (pp == ppMove || pp == ppLeft || pp == ppTop || pp == ppRight || pp == ppBottom ||
        pp == ppLeftTop || pp == ppRightTop || pp == ppRightBottom || pp == ppLeftBottom))
    {
        if (e.oldRoot)
        {
            e.oldRoot->anchors();
            e.oldRoot->align();
        }
        View* newRoot = e.oper.object->root();
        if (newRoot && newRoot != e.oldRoot)
        {
            newRoot->anchors();
            newRoot->align();
        }
    }
}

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

VScroll::VScroll()
{
    vertGrad(true);
    style(&scrollGradStyle);
    service(true);
    disableService(true);
    disableGroup(true);
    disableResize(true);
    disableMove(true);
    showGradient(true);
    disableCurParX(true);
    disableCurParY(true);
    borderStyle(bsNone);
}

void VScroll::onMouseLeaveInternal()
{
    View* r = root();
    View* pa = window.prevActive();
    if (pa)
    {
        pa->active(true);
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
    window.drawRect(rr, Blue);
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

HScroll::HScroll()
{
    style(&scrollGradStyle);
    service(true);
    disableService(true);
    disableGroup(true);
    disableResize(true);
    disableMove(true);
    showGradient(true);
    disableCurParX(true);
    disableCurParY(true);
    borderStyle(bsNone);
}

void HScroll::onMouseLeaveInternal()
{
    View* r = root();
    View* pa = window.prevActive();
    if (pa)
    {
        pa->active(true);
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
    View* rr = root();
    if (rr->table())
    {
        View* v = rr->at(0);
        if (v) v->parallX(round(v->pointByPosX(p)));
    }
    else rr->parallX(round(rr->pointByPosX(p)));
    e.handled = true;
}

void HScroll::onOperProcessInternal()
{
    if (!root()) return;
    RectF r = gclient();
    Event& e = event();
    float p = (e.mouseX - r.a.x) / (r.b.x - r.a.x + 1);
    if (p < 0.0f) p = 0.0f; else if (p > 1.0f) p = 1.0f;
    View* rr = root();
    if (rr->table())
    {
        View* v = rr->at(0);
        if (v) v->parallX(round(v->pointByPosX(p)));
    }
    else rr->parallX(round(rr->pointByPosX(p)));
    e.handled = true;
}

void HScroll::drawAfter()
{
    if (!root()) return;
    float p;
    View* rp = root();
    if (rp->table())
    {
        View* v = rp->at(0);
        p = v ? v->posByPointX(v->parallX()) : 0;
    }
    else p = rp->posByPointX(rp->parallX());
    RectF r = gclient();
    float dc = root()->serviceSize() / 2;
    float x = r.a.x + p * (r.b.x - r.a.x + 1);
    RectF rr(x - dc, r.a.y, x + dc, r.b.y);
    window.drawRect(rr, Blue);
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
    vertGrad(true);
    style(&scrollGradStyle);
    service(true);
    disableService(true);
    disableGroup(true);
    disableResize(true);
    disableMove(true);
    showGradient(true);
    disableCurParX(true);
    disableCurParY(true);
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
    vertGrad(true);
    style(&scrollGradStyle);
    service(true);
    disableService(true);
    disableGroup(true);
    disableResize(true);
    disableMove(true);
    showGradient(true);
    disableCurParX(true);
    disableCurParY(true);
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
    View* v = this->root();
    while (true)
    {
        if (!v) break;
        if (v->context()) return v->context();
        v = v->root();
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
        RectF rr = tr.symbolRect(L'Щ', 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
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
        if (v->disableCurParX()) rr.b.x = -1;
        if (v->disableCurParY()) rr.b.y = -1;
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
    saveClass<Style*>(buffer, tab, "style", _style, classes);
    saveInt(buffer, tab, "cellId", _cellId);
    saveRectF(buffer, tab, "rect", _rect);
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
    saveDouble(buffer, tab, "shadowIntensity", (double)_shadowIntensity);
    saveVector2F(buffer, tab, "shadowOffset", _shadowOffset);
    DataValue::saveFields(buffer, tab, classes);
    saveInt(buffer, tab, "hAlign", (int)_hAlign);
    saveInt(buffer, tab, "vAlign", (int)_vAlign);
    saveVector2I(buffer, tab, "selStart", _selStart);
    saveVector2I(buffer, tab, "selEnd", _selEnd);
    saveClass<View*>(buffer, tab, "item", _item, classes);
    saveClass<View*>(buffer, tab, "context", _context, classes);
    saveClass<View*>(buffer, tab, "console", _console, classes);
}

bool View::loadFields(JSONData* data, LS2Array* classes)
{
    if (!VIEW::loadFields(data, classes)) return false;
    Style* st;
    if (!loadClass<Style*>(st, data, "style", classes)) return false;
    tagSet(&_style, st);
    if (!loadInt(_cellId, data, "cellId")) return false;
    if (!loadRectF(_rect, data, "rect")) return false;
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
    if (!loadFloat(_shadowIntensity, data, "shadowIntensity")) return false;
    if (!loadVector2F(_shadowOffset, data, "shadowOffset")) return false;
    if (!DataValue::loadFields(data, classes)) return false;
    if (!loadInt((int&)_hAlign, data, "hAlign")) return false;
    if (!loadInt((int&)_vAlign, data, "vAlign")) return false;
    if (!loadVector2I(_selStart, data, "selStart")) return false;
    if (!loadVector2I(_selEnd, data, "selEnd")) return false;
    View* v;
    if (!loadClass<View*>(v, data, "item", classes)) return false;
    tagSet(&_item, v);
    if (!loadClass<View*>(v, data, "context", classes)) return false;
    tagSet(&_context, v);
    if (!loadClass<View*>(v, data, "console", classes)) return false;
    tagSet(&_console, v);
    return true;
}

void View::copyFields(const void* ptr)
{
    VIEW::copyFields(ptr);
    View* v = (View*)ptr;
    _cellId = v->_cellId;
    _rect = v->_rect;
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
    _shadowIntensity = v->_shadowIntensity;
    _shadowOffset = v->_shadowOffset;
    DataValue::copyFields(v);
    _hAlign = v->_hAlign;
    _vAlign = v->_vAlign;
    _selStart = v->_selStart;
    _selEnd = v->_selEnd;
    tagSet(&_item, v->_item);
    tagSet(&_context, v->_context);
    tagSet(&_console, v->_console);
    tagSet(&_style, v->_style);
}

void View::analizeActive(View* curr, View* oldActive, const ViewArray& oldArray, const ViewArray& newArray)
{
    int oc = oldArray.count();
    int nc = newArray.count();
    bool wasThis = false;
    View* vv = nullptr, *v;
    for (int i = std::max(oc, nc) - 1; i >= 0; i--)
    {
        View* ov = i < oc ? oldArray.at(i) : nullptr;
        View* nv = i < nc ? newArray.at(i) : nullptr;
        if (ov == nv && wasThis) break;
        if (ov && ov != nv)
        {
            if (ov->canEvent())
            {
                if (ov->_flags.get(0))
                {
                    ov->_flags.set(0, false);
                    if (!ov->disableFocus()) ov->onLeave();
                }
            }
            else ov->_flags.set(0, false);
        }
        if (nv)
        {
            if (nv->canEvent())
            {
                if (!wasThis && nv->editView()) vv = nv;
                if (!nv->_flags.get(0))
                {
                    nv->_flags.set(0, true);
                    window.active(nv);
                    if (!nv->disableFocus()) nv->onEnter();
                }
            }
            else nv->_flags.set(0, true);
        }
        if (nv == curr) wasThis = true;
    }
    if (!vv)
    {
        v = newArray.at(newArray.count() - 1);
        while (v && !v->canEvent()) v = v->root();
    }
    else v = vv;
    window.active(v);
    if (v && v != oldActive && v) v->correctViewHieractly();
    if (v && v->service()) window.prevActive(oldActive);
}

void View::createOldActive(ViewArray& oldArray)
{
    View* v = window.active();
    bool f = true;
    int c;
    while (f && v && (c = v->count()))
    {
        f = false;
        for (int i = 0; i < c; i++)
        {
            View* vv = v->at(i);
            if (vv && vv->_flags.get(0)) { f = true; v = vv; break; }
        }
    }
    while (v)
    {
        oldArray.insert(0, v);
        v = v->root();
    }
}

void View::createNewActive(View* curr, ViewArray& newArray, bool dir)
{
    if (!curr) return;
    View* v = curr;
    ViewArray tempArray;
    while (v)
    {
        tempArray.insert(0, v);
        v = v->root();
    }
    for (int i = 0, c = tempArray.count(); i < c; i++)
    {
        View* vv = tempArray.at(i);
        if (vv->canEvent()) v = vv; else break;
    }
    if (v == curr)
    {
        while (v && v->count())
        {
            View* vv = nullptr;
            for (int c = v->count(), i = dir ? 0 : c - 1, di = dir ? 1 : -1; i >= 0 && i < c; i += di)
            {
                View* cv = v->at(i);
                if (cv->canEvent())
                {
                    vv = cv;
                    break;
                }
            }
            if (!vv) break;
            v = vv;
        }
    }
    while (v)
    {
        newArray.insert(0, v);
        v = v->root();
    }
}

void View::active(bool active, bool dir)
{
    if (!root() && !main() || (window.modal() && !inModal())) return;
    if (active)
    {
        View* v = window.active();
        if (this == v) return;
        View *oldActive = v;
        ViewArray oldArray;
        ViewArray newArray;
        createOldActive(oldArray);
        createNewActive(this, newArray, dir);
        analizeActive(this, oldActive, oldArray, newArray);
    }
    else
    {
        int c;
        View* v = window.active();
        bool f = true;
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
            if (v->canEvent() && v->_flags.get(0))
            {
                v->_flags.set(0, false);
                if (!v->disableFocus()) v->onLeave();
            }
            else v->_flags.set(0, false);
            v = v->root();
        }
        window.active(nullptr);
    }
    event().handled = false;
}

void View::correctViewHieractly()
{
    View* r = this;
    RectF c = gclient();
    while (true)
    {
        if (!c) break;
        if (r->canEvent() && r->active())
        {
            r->correctView(c);
            //if (editView()) scrollTo();
        }
        c &= r->gclient();
        r = r->root();
        if (!r) break;
    }
}

void View::correctView(RectF c)
{
    View* root = this->root();
    if (!root) return;
    if (root->disableCorrectView()) return;
    RectF r = clientRect();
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

void View::changeRootByIndex(View* newRoot, int index)
{
    tagLink(this);

    View* r = root();
    RectF oldRect;
    bool req = r != newRoot;
    if (req) oldRect = grect();
    if (r) ((VIEW*)r)->remove(this);
    if (newRoot) ((VIEW*)newRoot)->insert(index, this);
    if (req && newRoot) grect(oldRect);

    if (active() && r != newRoot)
    {
        View* oldActive = r;
        ViewArray oldArray;
        while (r) { oldArray.insert(0, r); r = r->root(); }
        ViewArray newArray;
        r = newRoot;
        while (r) { newArray.insert(0, r); r = r->root(); }
        analizeActive(this, oldActive, oldArray, newArray);
    }

    tagFree(this);
}

void View::changeRoot(View* newRoot, Vector2F p)
{
    int i = -1;
    if (newRoot)
    {
        i = 0;
        if (newRoot->container() && p >= 0 && !disableAlign())
        {
            int j = newRoot->index();
            p -= offs();
            int c = newRoot->count();
            bool db = drawBack();
            if (newRoot->alignHoriz())
            {
                for (; i < c; i++)
                {
                    View* v = newRoot->at(db ? c - i - 1 : i);
                    if (v == this || (!v->visible() && !v->alignUnvisible()) || v->disableAlign() || !v->rect()) continue;
                    if (p.x < v->rect().b.x) break;
                }
            }
            else
            {
                for (; i < c; i++)
                {
                    View* v = newRoot->at(db ? c - i - 1 : i);
                    if (v == this || (!v->visible() && !v->alignUnvisible()) || v->disableAlign() || !v->rect()) continue;
                    if (p.y < v->rect().b.y) break;
                }
            }
            if (db) i++;
        }
        else i = newRoot->count();
        if (i > index()) i--;
    }
    changeRootByIndex(newRoot, i);
}

void View::align()
{
    if (!container()) return;
    RectF r = rect();
    if (!r) return;
    RectF c = client();
    if (!c) return;
    float kx = 1.0f, ky = 1.0f, x = 0, y = 0;
    ViewArray array;
    for (int i = 0, cc = count(); i < cc; i++)
    {
        View* v = at(i);
        if (v->disableAlign() || v->service()) continue;
        if (!(v->visible() || v->alignUnvisible())) continue;
        if (alignInverse()) array.insert(0, v); else array.add(v);
    }
    int cnt = array.count();
    if (!cnt) return;
    if (cnt && alignProp())
    {
        Vector2F size = 0;
        float freesize = interval() * (cnt - 1);
        if (alignHoriz())
        {
            for (int i = 0; i < cnt; i++)
            {
                View* v = array.at(i);
                if (v->disableHProp()) freesize += v->rect().w();
                else size.x += v->rect().w();
            }
            kx = size.x < 1.0f ? 1.0f : (c.w() - freesize) / size.x;
        }
        else
        {
            for (int i = 0; i < cnt; i++)
            {
                View* v = array.at(i);
                if (v->disableVProp()) freesize += v->rect().h();
                else size.y += v->rect().h();
            }
            ky = size.y < 1.0f ? 1.0f : (c.h() - freesize) / size.y;
        }
    }
    RectF* rects = new RectF[cnt];
    float x0 = c.x0 - r.x0, y0 = c.y0 - r.y0;
    if (alignRB())
    {
        if (alignHoriz()) x0 += c.w(); else y0 += c.h();
        for (int i = cnt - 1; i >= 0; i--)
        {
            View* v = array.at(i);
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
            View* v = array.at(i);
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
    float w = 0, h = 0;
    for (int i = 0; i < cnt; i++)
    {
        RectF& r = rects[i];
        View* v = array.at(i);
        if (v->alignBorder()) { if (alignHoriz()) r.y1 = r.y0 + y - 1.0f; else r.x1 = r.x0 + x - 1.0f; }
        w += r.w() + interval();
        h += r.h() + interval();
    }
    if (cnt) { w -= interval(); h -= interval(); }
    w = !alignHoriz() ? c.w() : std::round((c.w() - w) / 2);
    h = alignHoriz() ? c.h() : std::round((c.h() - h) / 2);
    Vector2F dc(alignHorizCenter() ? w : 0, alignVertCenter() ? h : 0);
    for (int i = 0; i < cnt; i++) array.at(i)->rect(rects[i] + dc);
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
                w = tr.textRect(s, 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle()).w();
            }
            else h = (h + interval()) * std::min(5, ((View*)this)->lines()->count() + 1) - interval();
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

ViewArray View::drawArray() const
{
    ViewArray res;
    View* a = nullptr;
    View* s = nullptr;
    int j = 0;
    RectF cc = gclient();
    if (drawBack())
    {
        for (int i = count() - 1; i >= 0; i--)
        {
            View* v = at(i);
            if (v->visible() && (v->grect() & cc))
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
            if (v->visible() && (v->grect() & cc))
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

ViewArray View::eventArray() const
{
    ViewArray r = drawArray();
    r.reverse();
    return r;
}

View* View::getService() const
{
    ViewArray ea = eventArray();
    if (ea.count())
    {
        View* v = ea.at(0);
        if (v->service()) return v;
    }
    return nullptr;
}

View* View::pointInInternal(const Vector2F& p, View* exclude, const RectF& client) const
{
    ViewArray eA = eventArray();
    RectF thisClient = client & this->gclient();
    for (int i = 0, c = eA.count(); i < c; i++)
    {
        View* v = eA.at(i);
        if (!v->canEvent() || v == exclude) continue;
        RectF r = v->grect() & thisClient;
        if (r.in(p)) return v->pointInInternal(p, exclude, r);
    }
    return canEvent() && grect().in(p) && this != exclude ? const_cast<View*>(this) : nullptr;
}

void View::correctPointPositionOut(PointPosition& pp) const
{
    //View* r = root();
    //if (r && r->container() && r->alignClient())
    //{
    //    bool fh = r->alignHoriz() && (pp == ppLeft || pp == ppRight);
    //    bool fv = !r->alignHoriz() && (pp == ppTop || pp == ppBottom);
    //    if (!fh && !fv)
    //    {
    //        pp = ppNone;
    //        return;
    //    }
    //}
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
}

PointPositionResult View::pointPositionOutInternal(const Vector2F& p, float dc, const RectF& client) const
{
    ViewArray eA = eventArray();
    for (int i = 0, c = eA.count(); i < c; i++)
    {
        View* v = eA.at(i);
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
        View* v = eA.at(i);
        if (!v->visible() || !v->rect()) continue;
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
    
        ViewArray eA = eventArray();
        RectF thisClient = client & gclient();
        for (int i = 0, c = eA.count(); i < c; i++)
        {
            View* v = eA.at(i);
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

void View::drawShadow()
{
    if (_shadowIntensity <= 0.0f) return;
    RectF shadowRect(grect() + _shadowOffset);
    byte dark = (byte)(255 * (1.0f - _shadowIntensity));
    window.drawRect(shadowRect, RGBAColor(dark, dark, dark, 200));
}

void View::drawGradient(RectF c, RGBAColor c0, RGBAColor c1, bool vertGrad)
{
    c &= grect();
    if (!c) return;

    if (vertGrad) {
        // ВЕРТИКАЛЬНЫЙ ОБЪЕКТ - градиент по горизонтали
        float centerX = (c.x0 + c.x1) * 0.5f;

        // Левая половина: слева c0, справа c1 (у центра)
        RGBAColor gradLeft[4];
        gradLeft[0] = c0;  // левый-верхний
        gradLeft[1] = c1;  // правый-верхний
        gradLeft[2] = c1;  // правый-нижний
        gradLeft[3] = c0;  // левый-нижний

        RectF leftHalf(c.x0, c.y0, centerX, c.y1);
        window.drawRectGrad(leftHalf, gradLeft);

        // Правая половина: слева c1 (у центра), справа c0
        RGBAColor gradRight[4];
        gradRight[0] = c1;  // левый-верхний
        gradRight[1] = c0;  // правый-верхний
        gradRight[2] = c0;  // правый-нижний
        gradRight[3] = c1;  // левый-нижний

        RectF rightHalf(centerX + 1, c.y0, c.x1, c.y1);
        window.drawRectGrad(rightHalf, gradRight);
    }
    else {
        // ГОРИЗОНТАЛЬНЫЙ ОБЪЕКТ - градиент по вертикали
        float centerY = (c.y0 + c.y1) * 0.5f;

        // Верхняя половина: от c0 (сверху) к c1 (снизу, у центра)
        RGBAColor gradTop[4];
        gradTop[0] = c0;  // левый-верхний
        gradTop[1] = c0;  // правый-верхний
        gradTop[2] = c1;  // левый-нижний
        gradTop[3] = c1;  // правый-нижний

        RectF topHalf(c.x0, c.y0, c.x1, centerY);
        window.drawRectGrad(topHalf, gradTop);

        // Нижняя половина: от c1 (сверху, у центра) к c0 (снизу)
        RGBAColor gradBottom[4];
        gradBottom[0] = c1;  // левый-верхний (у центра)
        gradBottom[1] = c1;  // правый-верхний (у центра)
        gradBottom[2] = c0;  // левый-нижний
        gradBottom[3] = c0;  // правый-нижний

        RectF bottomHalf(c.x0, centerY + 1, c.x1, c.y1);
        window.drawRectGrad(bottomHalf, gradBottom);
    }
}

void View::drawBackground()
{
    if (!withoutBackground())
    {
        if (showDisableGround() && !enabled())
        {
            RGBAColor c0 = style()->color(clDisableGround);
            if (showGradient())
            {
                //c0.a = 255;
                byte dc = 60;
                RGBAColor c(c0.r <= 255 - dc ? c0.r + dc : 255, c0.g <= 255 - dc ? c0.g + dc : 255, c0.b <= 255 - dc ? c0.b + dc : 0, c0.a);
                RGBAColor c1(c0.r > dc ? c0.r - dc : 0, c0.g > dc ? c0.g - dc : 0, c0.b > dc ? c0.b - dc : 0, c0.a);
                drawGradient(grect(), c, c1, vertGrad());
            }
            else window.drawRect(grect(), c0);
        }
        else if (showActiveGround() && this == window.active())
        {
            RGBAColor c0 = style()->color(clActiveGround);
            if (showGradient())
            {
                //c0.a = 255;
                byte dc = 60;
                RGBAColor c(c0.r <= 255 - dc ? c0.r + dc : 255, c0.g <= 255 - dc ? c0.g + dc : 255, c0.b <= 255 - dc ? c0.b + dc : 0, c0.a);
                RGBAColor c1(c0.r > dc ? c0.r - dc : 0, c0.g > dc ? c0.g - dc : 0, c0.b > dc ? c0.b - dc : 0, c0.a);
                drawGradient(grect(), c1, c, vertGrad());
            }
            else window.drawRect(grect(), c0);
        }
        else if (showGradient()) drawGradient(grect(), style()->color(clBGGrad0), style()->color(clBGGrad2), vertGrad());
        else window.drawRect(grect(), style()->color(clBackGround));
        if (_image) drawImage(_image, margin().a, _imageAlign, _alpha, _colorKey, _threshold);
        if (showTesseract())
        {
            RectF c = client();
            c -= c.a;
            drawTesseract(c);
        }
    }
}

void View::drawAfter()
{
}

void View::drawBorder()
{
    RectF r = grect();
    if (_borderStyle == bsConvex)
    {
        window.drawLine(r.x0, r.y0, r.x1, r.y0, style()->color(clLightBorder));
        window.drawLine(r.x0, r.y0, r.x0, r.y1, style()->color(clLightBorder));
        window.drawLine(r.x0, r.y1, r.x1, r.y1, style()->color(clDarkBorder));
        window.drawLine(r.x1, r.y0, r.x1, r.y1, style()->color(clDarkBorder));
    }
    else if (_borderStyle == bsConcave)
    {
        window.drawLine(r.x0, r.y0, r.x1, r.y0, style()->color(clDarkBorder));
        window.drawLine(r.x0, r.y0, r.x0, r.y1, style()->color(clDarkBorder));
        window.drawLine(r.x0, r.y1, r.x1, r.y1, style()->color(clLightBorder));
        window.drawLine(r.x1, r.y0, r.x1, r.y1, style()->color(clLightBorder));
    }
    else if (_borderStyle == bsFlat)
    {
        window.drawLine(r.x0, r.y0, r.x1, r.y0, style()->color(clLightBorder));
        window.drawLine(r.x0, r.y0, r.x0, r.y1, style()->color(clLightBorder));
        window.drawLine(r.x0, r.y1, r.x1, r.y1, style()->color(clLightBorder));
        window.drawLine(r.x1, r.y0, r.x1, r.y1, style()->color(clLightBorder));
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

    r &= parentClip;
    window.setScissor(r);
    drawBackground();
    drawBorder();
    drawBefore();

    RectF c = gclient();
    if (!c) return;
    RectF childrenClip = currentClip & c;
    if (!childrenClip) return;
    window.setScissor(childrenClip);
    drawText();
    ViewArray dA = drawArray();
    for (int i = 0, c = dA.count(); i < c; i++)
    {
        View* v = dA.at(i);
        RectF currClip = v->clientRect() & parentClip;
        if (!currClip) continue;
        window.setScissor(currClip);
        if (v->visible()) v->draw(currClip);
    }

    window.setScissor(r);
    drawAfter();
}

void View::drawImage(ImageData* imageData, float x, float y, ImageAlign align, unsigned char alpha, RGBAColor colorKey, float threshold, RectF clientArea) const
{
    if (!imageData) return;
    if (!imageData->valid()) return;

    // Получаем текущее отсечение из window
    RectF currentScissor = window.scissorClip(); // Должен возвращать _scissorClip
    if (!clientArea) clientArea = gclient();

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
        drawY = clientArea.y0 + y;
        break;

    case iaLeftBottom:
        drawX = clientArea.x0 + x;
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
        drawX = clientArea.x0 + x;
        drawY = clientArea.y0 + (clientArea.h() - imgHeight) / 2.0f + y;
        break;

    case iaRightCenter:
        drawX = clientArea.x1 - imgWidth - x;
        drawY = clientArea.y0 + (clientArea.h() - imgHeight) / 2.0f + y;
        break;

    case iaCenterTop:
        drawX = clientArea.x0 + (clientArea.w() - imgWidth) / 2.0f + x;
        drawY = clientArea.y0 + y;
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
    clear(_main->style()->color(clBackGround));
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
    {
        r.a.x += e.mouseX - e.mouseXP;
        if (r.w() >= ms.x && r.a.x >= rc.a.x) rect(r);
        break;
    }
    case ppRight:
        r.b.x += e.mouseX - e.mouseXP;
        if (r.w() >= ms.x && r.b.x <= rc.b.x) rect(r);
        break;
    case ppTop:
        r.a.y += e.mouseY - e.mouseYP;
        if (r.h() >= ms.y && r.a.y >= rc.a.y) rect(r);
        break;
    case ppBottom:
        r.b.y += e.mouseY - e.mouseYP;
        if (r.h() >= ms.y && r.b.y <= rc.b.y) rect(r);
        break;
    case ppLeftTop:
        r.a.x += e.mouseX - e.mouseXP;
        r.a.y += e.mouseY - e.mouseYP;
        if (r.w() >= ms.x || r.h() >= ms.y)
        {
            if (r.w() < ms.x || r.a.x < rc.a.x) r.a.x = r0.a.x;
            else if (r.h() < ms.y || r.a.y < rc.a.y) r.a.y = r0.a.y;
            rect(r);
        }
        break;
    case ppRightTop:
        r.b.x += e.mouseX - e.mouseXP;
        r.a.y += e.mouseY - e.mouseYP;
        if (r.w() >= ms.x || r.h() >= ms.y)
        {
            if (r.w() < ms.x || r.b.x > rc.b.x) r.b.x = r0.b.x;
            else if (r.h() < ms.y || r.a.y < rc.a.y) r.a.y = r0.a.y;
            rect(r);
        }
        break;
    case ppRightBottom:
        r.b.x += e.mouseX - e.mouseXP;
        r.b.y += e.mouseY - e.mouseYP;
        if (r.w() >= ms.x || r.h() >= ms.y)
        {
            if (r.w() < ms.x || r.b.x > rc.b.x) r.b.x = r0.b.x;
            else if (r.h() < ms.y || r.b.y > rc.b.y) r.b.y = r0.b.y;
            rect(r);
        }
        break;
    case ppLeftBottom:
        r.a.x += e.mouseX - e.mouseXP;
        r.b.y += e.mouseY - e.mouseYP;
        if (r.w() >= ms.x || r.h() >= ms.y)
        {
            if (r.w() < ms.x || r.a.x < rc.a.x) r.a.x = r0.a.x;
            else if (r.h() < ms.y || r.b.y > rc.b.y) r.b.y = r0.b.y;
            rect(r);
        }
        break;
    case ppMove:
    {
        gr = grect();
        p = { e.mouseX - e.mouseXP, e.mouseY - e.mouseYP };
        gr += p;
        if (!(gr & main()->gclient())) gr = grect();
        grect(gr);
        p = { e.mouseX, e.mouseY };
        View* v = pointIn(p, this, true);
        changeRoot(v, p);
        break;
    }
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
    if (pp != ppSelect && pp != ppMove && !disableAlign())
    {
        View* r = this->root();
        if (r &&  r->container())
        {
            RectF rr = rect();
            for (int i = 0, c = r->count(); i < c; i++)
            {
                View* v = r->at(i);
                if (!v->enabled() || !(v->visible() || v->alignUnvisible()) || !v->rect() || v->disableAlign() || !v->alignBorder()) continue;
                RectF rect = v->rect();
                if (r->alignHoriz()) rect.b.y = rect.a.y + rr.b.y - rr.a.y;
                else rect.b.x = rect.a.x + rr.b.x - rr.a.x;
                v->_rect = rect;
            }
            if (r->alignProp())
            {
                ViewArray a;
                float freesize = (r->alignHoriz() ? rr.w() : rr.h()) + (r->count() - 1) * r->interval();
                float size = 0;
                for (int i = 0, c = r->count(); i < c; i++)
                {
                    View* v = r->at(i);
                    if (v == this || !(v->visible() || v->alignUnvisible()) || !v->rect() || v->disableAlign()) continue;
                    if (r->alignHoriz()) { if (v->disableHProp()) freesize += v->rect().w(); else size += v->rect().w(); }
                    else { if (v->disableVProp()) freesize += v->rect().h(); else size += v->rect().h(); }
                    a.add(v);
                }
                int c = a.count();
                float k = ((r->alignHoriz() ? r->client().w() : r->client().h()) - freesize) / size;

                for (int i = 0; i < c; i++)
                {
                    View* v = a.at(i);
                    RectF rr = v->rect();
                    Vector2F as = rr.s();
                    Vector2F ms = v->minSize();
                    if (r->alignHoriz())
                    {
                        float dx = round(as.x * (v->disableHProp() ? 1.0f : k));
                        if (dx < ms.x) dx = ms.x;
                        rr.x1 = rr.x0 + dx - 1.0f;
                    }
                    else
                    {
                        float dy = round(as.y * (v->disableVProp() ? 1.0f : k));
                        if (dy < ms.y) dy = ms.y;
                        rr.y1 = rr.y0 + dy - 1.0f;
                    }
                    v->_rect = rr;
                }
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
                if (!multiLine())
                {
                    Lines* ll = lines();
                    ustring* str = ll ? ll->at(0) : nullptr;
                    int ls = str ? str->count() : 0;
                    if (pp.x > ls) pp.x = ls;
                }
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
            if (v.x > s->count())
            {
                selStart(Z_V2I);
                selEnd(Vector2I(s->count(), 0));
            }
            else
            {
                selStart(Vector2I(v.x, 0));
                selStart(selEnd());
            }
        }
        else selStart(selEnd());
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
    if (editView())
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
}

View* View::activeNext(int from, int dc, bool dir)
{
    int idx = from >= 0 ? from : activeIndex();
    if (dc <= 0)
    {
        if (idx < 0) return nullptr;
        View* v = at(idx);
        if (!v) return nullptr;
        if (v->canEvent())
        {
            if (!v->active()) v->active(true);
            return v;
        }
        else dc = 1;
    }
    if (idx < 0) return nullptr;
    int di = dir ? 1 : -1, c = count(), j = 0;
    idx += di;
    View* v = nullptr;
    while (idx >= 0 && idx < c)
    {
        View* vv = at(idx);
        if (vv && vv->canEvent())
        {
            dc--;
            if (dc <= 0) { v = vv; break; }
        }
        idx += di;
        j++;
    }
    if (!v && (activeCircle() && event().key != GLFW_KEY_TAB || this == main()))
    {
        idx = dir ? 0 : c - 1;
        while (idx >= 0 && idx < c && j < c)
        {
            View* vv = at(idx);
            if (vv && vv->canEvent())
            {
                dc--;
                if (dc <= 0) { v = vv; break; }
            }
            idx += di;
            j++;
        }
    }
    if (v && dc <= 0) v->active(true);
    return v;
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

void View::aKey()
{
    if (window.control())
    {
        Event& e = event();
        selStart(Z_V2I);
        if (lcount()) selEnd(Vector2I(lcount(lcount() - 1), lcount() - 1));
        else selEnd(Z_V2I);
        e.handled = true;
    }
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
    checkSel();
}

void View::upKey()
{
    Event& d = event();
    bool res = addSelEndUD(-1);
    if (res) checkSel();
    d.handled = multiLine();
}

void View::downKey()
{
    Event& d = event();
    bool res = addSelEndUD(1);
    if (res) checkSel();
    d.handled = multiLine();
}

void View::pageUpKey()
{
    Event& d = event();
    bool res = addSelEndUD((int)(-rect().h() / (lineHeight() + interval()) - 1));
    if (res) checkSel();
    d.handled = multiLine();
}

void View::pageDownKey()
{
    Event& d = event();
    bool res = addSelEndUD((int)(rect().h() / (lineHeight() + interval()) - 1));
    if (res) checkSel();
    d.handled = multiLine();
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

void View::insSelected()
{
    lines()->eventStart(selStart(), selEnd(), squareSel(), insertMode());
    delSelected();
    fromClipboard();
    lines()->eventEnd(selStart(), selEnd(), squareSel(), insertMode());
}

void View::vKey()
{
    if (window.control() && !readOnly() && inEdit())
    {
        Event& d = event();
        insSelected();
        d.handled = true;
    }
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
        insSelected();
        d.handled = true;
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
    if (!readOnly() && inEdit() && multiLine() && !window.control() && !window.control() && !window.alt())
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
            if (isSelected()) delSelected(); else lines()->strSplit(selEnd());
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

View* View::activeNextString(int dc, bool dir)
{
    if (dc <= 0)
    {
        if (active()) return this;
        dc = 0;
    }
    View* r, *r2;
    r = root();
    if (r)
    {
        r2 = r->root();
        if (r2 && r2->table())
        {
            int idx1 = r->find(this);
            int idx2 = r2->find(r);
            if (idx1 >= 0 && idx2 >= 0)
            {
                int di = dir ? 1 : -1, c = r2->count(), i = idx2 + (dc ? di : 0);
                View* vv;
                while (i >= 0 && i < c)
                {
                    vv = r2->at(i);
                    if (vv->canEvent()) dc--;
                    if (dc <= 0)
                    {
                        View* vvv = vv->activeNext(idx1, 0, true);
                        if (vvv) return vvv;
                    }
                    i += di;
                }
                if (r2->activeCircle())
                {
                    i = dir ? 0 : c;
                    while (i >= 0 && i < c)
                    {
                        vv = r2->at(i);
                        if (vv->canEvent()) dc--;
                        if (dc <= 0)
                        {
                            View* vvv = vv->activeNext(idx1, 0, true);
                            if (vvv) return vvv;
                        }
                        i += di;
                    }
                }
            }
            return this;
        }
    }
    return nullptr;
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
    ViewArray la = v->eventArray();
    for (int i = 0, c = la.count(); i < c; i++)
    {
        View* v = la.at(i);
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
    if (!visible() || !root || !root->visible()) return;
    if (inView(this, window.prevActive())) window.prevActive(nullptr);
    if (active()) { if (root && root->active()) window.active(root); else window.active(nullptr); }
    Event& e = event();
    if (inView(this, e.mouseObject)) e.mouseObject = root;
    if (inView(this, e.oper.object)) { e.oper.object = nullptr; e.oper.pointPosition = ppNone; }
    onLeave();
    onMouseLeave();
    root->onMouseEnter();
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
        View* v = _event.oper.object;
        if ((pp == ppSelect || pp == ppMove || pp == ppLeft || pp == ppTop || pp == ppRight || pp == ppBottom ||
            pp == ppLeftTop || pp == ppRightTop || pp == ppRightBottom || pp == ppLeftBottom) && v)
        {
            if (_event.type == EventType::MouseReleased && _event.mouseButton == _event.operButton)
            {
                v->onOperEnd();
                _event.oper.pointPosition = ppNone;
                _event.operTick = 0;
                _event.oper.object = nullptr;
                cursor(ppNone);
                mouseChange();
                return res;
            }
            if (_event.type == EventType::MouseMoved)
            {
                main()->setInvisibleTempWindows(_event.oper.object);
                _event.oper.object->onOperProcess();
                _event.mouseXP = _event.mouseX;
                _event.mouseYP = _event.mouseY;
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
        _event.operButton = _event.mouseButton;
        _event.oldRect = ppR.object->rect();
        _event.mouseXP = _event.mouseX;
        _event.mouseYP = _event.mouseY;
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

    View* object = main()->pointIn(Vector2F(_event.mouseX, _event.mouseY), nullptr, false);
    ppR.object = object;
    ppR.pointPosition = ppMove;

    if (res && ppR.object && (ppR.pointPosition == ppMove || ppR.object->service()) && ppR.object && _event.type == EventType::MouseMoved && ppR.object->canEvent())
    {
        if (mouseButtons(GLFW_MOUSE_BUTTON_LEFT) && (ppR.object->service() || !ppR.object->disableSelect()))
        {
            ppR.pointPosition = ppR.object->service() ? ppMove : ppSelect;
            _event.oper = ppR;
            _event.p = Vector2F(_event.mouseX, _event.mouseY);
            if (ppR.pointPosition == ppMove) _event.oldRect = ppR.object->grect();
            else _event.oldRect = ppR.object->rect();
            _event.operButton = _event.mouseButton;
            _event.oldRoot = ppR.object->root();
            _event.operTick = 0;
            _event.mouseXP = _event.mouseX;
            _event.mouseYP = _event.mouseY;
            ppR.object->active(true);
            ppR.object->onOperBegin();
            cursor(ppR.pointPosition);
            return res;
        }
        else if (mouseButtons(GLFW_MOUSE_BUTTON_RIGHT) && !ppR.object->service())
        {
            View* v = ppR.object, *vv = v;
            while (v && (!v->canEvent() || v->disableMove())) v = v->root();
            if (v)
            {
                ppR.object = v;
                _event.oper = ppR;
                _event.p = Vector2F(_event.mouseX, _event.mouseY);
                if (ppR.pointPosition == ppMove) _event.oldRect = ppR.object->grect();
                else _event.oldRect = ppR.object->rect();
                _event.operButton = _event.mouseButton;
                _event.operTick = 0;
                _event.mouseXP = _event.mouseX;
                _event.mouseYP = _event.mouseY;
                _event.oldRoot = v->root();
                vv->active(true);
                ppR.object->onOperBegin();
                cursor(ppR.pointPosition);
                return res;
            }
        }
    }

    if (res && _event.type == EventType::MouseDoubleClicked && ppR.object)
    {
        View* r = ppR.object;
        r->active(true);
        while (r && !_event.handled)
        {
            if (r->canEvent()) r->onMouseDoubleClick();
            r = r->root();
        }
        _event.type = EventType::MousePressed;
        _event.handled = false;
        return res;
    }

    if (res && _event.type == EventType::MousePressed && ppR.object)
    {
        View* r = ppR.object, *x = nullptr;
        if (!r->service()) main()->setInvisibleTempWindows(r);
        r->active(true);
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_LEFT)
        {
            while (r && !_event.handled)
            {
                if (r->canEvent()) r->onMouseLeftPressed();
                r = r->root();
            }
            return res;
        }
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_RIGHT)
        {
            while (r && !_event.handled)
            {
                if (r->canEvent()) r->onMouseRightPressed();
                r = r->root();
            }
            return res;
        }
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_MIDDLE)
        {
            while (r && !_event.handled)
            {
                if (r->canEvent()) r->onMouseMiddlePressed();
                r = r->root();
            }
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
                if (r->canEvent()) r->onMouseLeftReleased();
                r = r->root();
            }
            return res;
        }
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_RIGHT)
        {
            while (r && !_event.handled)
            {
                if (r->canEvent()) r->onMouseRightReleased();
                r = r->root();
            }
            return res;
        }
        if (_event.mouseButton == GLFW_MOUSE_BUTTON_MIDDLE)
        {
            while (r && !_event.handled)
            {
                if (r->canEvent()) r->onMouseMiddleReleased();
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
            if (r->canEvent()) r->onMouseMove();
            r = r->root();
        }
        return res;
    }

    if (res && _event.type == EventType::MouseScrolled && ppR.object)
    {
        View* r = ppR.object;
        while (r && !_event.handled)
        {
            if (r->canEvent()) r->onMouseScroll();
            r = r->root();
        }
        return res;
    }

    if (res && _event.type == EventType::KeyPressed && active())
    {
        View* r = active();
        while (r && !_event.handled)
        {
            if (r->canEvent()) r->onKeyPressed();
            r = r->root();
        }
        return res;
    }

    if (res && _event.type == EventType::KeyReleased && active())
    {
        View* r = active();
        while (r && !_event.handled)
        {
            if (r->canEvent()) r->onKeyReleased();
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
            if (r->canEvent()) r->onCharInput();
            if (_event.handled && !r->disableCorrectView()) r->correctViewHieractly();
            r = r->root();
        }
        return res;
    }

    return res;
}

void View::checkSel() { if (!window.shift() || disableSelect()) clearSel(); }
float View::lineHeight() const { return tr.lineHeight(*style()->fontName(), style()->fontSize(), style()->fontStyle()); }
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
                if (rr) window.drawRect(rr, style()->color(clActiveGround));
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
                    if (rr) window.drawRect(rr, style()->color(clActiveGround));
                }
                if (_hAlign == alRight)
                {
                    RectF rr = tr.textRect(*s, 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
                    x0 = c.b.x - rr.w() + 1;
                }
                else if (_hAlign == alCenter)
                {
                    RectF rr = tr.textRect(*s, 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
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
                            currColor = &style()->color(clComment);
                            break;
                        case ltIdent:
                        {
                            Uint32 ch = s->at(j);
                            if (ch >= L'а' && ch <= L'я' || ch >= L'А' && ch <= L'Я' || ch == L'ё' || ch == L'Ё') currColor = &style()->color(clRusIdent);
                            else currColor = &style()->color(clIdent);
                            break;
                        }
                        case ltNumber:
                            currColor = &style()->color(clNumber);
                            break;
                        case ltOper:
                            currColor = &style()->color(clOper);
                            break;
                        case ltString:
                            currColor = &style()->color(clString);
                            break;
                        default:
                            currColor = &style()->color(clUnknown);
                            break;
                        };
                        x = tr.drawChar(s->at(j), x, y0, *style()->fontName(), style()->fontSize(), *currColor, style()->fontStyle());
                        xx = x + 1;
                    }
                }
                else xx = tr.drawText(*s, x0 + px, y0, *style()->fontName(), style()->fontSize(), style()->color(clFont), style()->fontStyle(), ERectF) + 1;
                if (!disableEOLn())
                {
                    RectF rr(xx, y0, xx + 1, y0 + h - 1);
                    rr &= c;
                    if (rr) window.drawRect(xx, y0, xx + 4, y0 + h - 1, style()->color(clEOLn));
                }
                y0 += h;
                if (editGrid()) window.drawRect(c.a.x, y0 - interval, c.b.x, y0 - 1, style()->color(clGrid));
            }
            if (!disableVActiveLines() && (!limitVActiveLines() || se.x >= 0 && se.x < maxl))
            {
                for (int i = i2 + 1; i <= i1; i++)
                {
                    RectF rr = positionRect(Vector2I(se.x, i));
                    rr.b.y += interval;
                    rr &= c;
                    if (rr) window.drawRect(rr, style()->color(clActiveGround));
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
                        Vector2F beg = position(Vector2I(ss.x, i));
                        Vector2F end = se.x >= 0 ? positionEnd(Vector2I(se.x, i)) : (position(Vector2I(ss.x, i)) + Vector2F(2, lineHeight() - 1));
                        rs = RectF(beg, end) & c;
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
                        Vector2F beg = position(Vector2I(x0, i));
                        Vector2F end = x1 >= 0 ? positionEnd(Vector2I(x1, i)) : (position(Vector2I(0, i)) + Vector2F(2, lineHeight() - 1));
                        rs = RectF(beg, end) & c;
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
            RectF rr = tr.textRect(*s, 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
            x0 = c.b.x - rr.w() + 1;
        }
        else if (_hAlign == alCenter)
        {
            RectF rr = tr.textRect(*s, 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
            x0 = round((c.a.x + c.b.x - rr.w() + 1) / 2);
        }
        x0 += parallX();
        float dx = pos.x - x0;
        int i = 0;
        for (; dx > 0; i++)
        {
            Uint32 sym = i < sc ? s->at(i) : chSpace;
            RectF sr = tr.symbolRect(sym, 0.0f, 0.0f, *style()->fontName(), style()->fontSize(), style()->fontStyle());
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
        if (!s) s = &sEmpty;
        int sc = s->count();
        float w = 0;
        if (_hAlign == alRight)
        {
            RectF rr = tr.textRect(*s, 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
            w = rr.w();
            x0 = c.b.x - w + 1;
        }
        else if (_hAlign == alCenter)
        {
            RectF rr = tr.textRect(*s, 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
            w = rr.w();
            x0 = round((c.a.x + c.b.x - w + 1) / 2);
        }
        x0 += parallX();
        res.x = x0;
        float dx;
        if (pos.x >= 0 && pos.x < sc) dx = tr.symbolRect(s->at(pos.x), 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle()).w();
        else dx = tr.textRect(" ", 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle()).w();
        if (pos.x <= 0)
        {
            Vector2F end(res.x + dx - 1, res.y + h - interval - 1);
            return RectF(res, end);
        }
        if (pos.x >= sc)
        {
            if (_hAlign == alLeft)
            {
                RectF rr = tr.textRect(s->substr(0, pos.x), 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
                w = rr.w() + dx * std::max(pos.x - sc, 0);
            }
            res.x += w;
            Vector2F end(res.x + dx - 1, res.y + h - interval - 1);
            return RectF(res, end);
        }
        RectF rr = tr.textRect(s->substr(0, pos.x), 0, 0, *style()->fontName(), style()->fontSize(), style()->fontStyle());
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

void View::alignTableSync(float size, int row)
{
    int c = count();
    for (int i = 0; i < c; i++)
    {
        View* vstr = at(i);
        if (!vstr->container() || vstr->service()) continue;
        else if (row < vstr->count())
        {
            View* vrow = vstr->at(row);
            RectF r = vrow->rect();
            if (r.w() != size)
            {
                r.w(size);
                vrow->rect(r);
            }
        }
        vstr->align();
    }
}

BEGIN(Label, public View)
public:
    Label(float w = -1, const ustring& text = "");
    Label* clone() const { return (Label*)View::clone(); }
END(Label)

Label::Label(float w, const ustring& text)
{
    disableScroll(true);
    disableMove(true);
    disableResize(true);
    disableVProp(true);
    readOnly(true);
    showActiveGround(false);
    editView(true);
    multiLine(false);
    highlighting(true);
    alignBorder(true);
    borderStyle(bsNone);
    value(new DataTag(new Lines, deText));
    name("Label");
    style(&transpStyle);
    showGradient(false);
    disableEOLn(true);
    value(new DataTag(new Lines(text)));
    if (w > 0)
    {
        RectF m = margin();
        Vector2F s = lineHeight() + m.a.y + m.b.y;
        rect(RectF(0, 0, w - 1, s.y));
    }
}

BEGIN(LineEdit, public View)
public:
    LineEdit(float w = -1, const ustring& text = "");
    LineEdit* clone() const { return (LineEdit*)View::clone(); }
    virtual Vector2F autoSize() const override;
END(LineEdit)

LineEdit::LineEdit(float w, const ustring& text)
{
    disableScroll(true);
    disableMove(true);
    disableResize(true);
    disableVProp(true);
    showActiveGround(true);
    editView(true);
    multiLine(false);
    highlighting(true);
    alignBorder(true);
    borderStyle(bsConcave);
    name("LineEdit");
    style(&transpStyle);
    showGradient(true);
    disableEOLn(false);
    value(new DataTag(new Lines(text)));

    if (w > 0)
    {
        RectF m = margin();
        Vector2F s = lineHeight() + m.a.y + m.b.y;
        rect(RectF(0, 0, w - 1, s.y));
    }
}

Vector2F LineEdit::autoSize() const
{
    Vector2F as = View::autoSize();
    if (as.x < 100 && !readOnly()) as.x = 100;
    return as;
}

void View::table(bool table, DataTag* value, int cellId)
{
    cellId >= View::classIdDef() ? cellId : LineEdit::classIdDef();
    this->cellId(cellId);
    _flags.set(7, table); //7 table
    disableGroup(false);
    this->value(value);
    if (table)
    {
        interval(2);
        _flags.set(1, true);  //1  container
        _flags.set(2, false); //2  alignHoriz
        clear();
        showGradient(false);
        if (value)
            for (int i = 0, c = value->count(); i < c; i++)
            {
                DataTag* v = value->at(i);
                View* horiz;
                horiz = new View(ERectF);
                horiz->style(&transpStyle);
                horiz->margin(zeroRect);
                horiz->_flags.set(1, true);   //1  container
                horiz->_flags.set(2, true);   //2  alignHoriz
                horiz->_flags.set(12, true);  //12 alignBorder
                horiz->showActiveGround(false);
                horiz->interval(2);
                horiz->showGradient(false);
                //horiz->disableMove(true);
                horiz->disableService(true);
                horiz->disableResizeL(true);
                horiz->disableResizeR(true);
                horiz->disableResizeT(true);
                //horiz->name(ustring("horiz") + (i + '0'));
                horiz->name(ustring("horiz") + numberFormat(i, 10, false, 0));
                horiz->value(v);
                ((VIEW*)this)->insert(-1, horiz);
                if (!i)
                {
                    horiz->disableCursor(true);
                    horiz->disableCurParY(true);
                }

                for (int j = 0, cc = v->count(); j < cc; j++)
                {
                    ClassInfo& ci = classArray.at(cellId);
                    View* hor = (View*)ci.classCreate()();
                    View* edit = hor->cellEdit();
                    edit->cellMode(true);
                    DataTag* dt = v ? v->at(j) : nullptr;
                    edit->value(dt);

                    View* cell = new View(ERectF);
                    cell->borderStyle(bsFlat);
                    cell->style(&transpStyle);
                    cell->container(true);
                    cell->alignHoriz(true);
                    cell->interval(0);
                    cell->editView(false);
                    cell->disableCursor(true);
                    cell->disableMove(true);
                    cell->showGradient(false);
                    cell->disableResizeL(true);
                    cell->disableResizeB(true);
                    cell->disableResizeT(true);
                    cell->disableService(true);
                    cell->disableCorrectView(true);
                    cell->name("cell");
                    cell->value(dt);
                    if (!j)
                    {
                        cell->readOnly(true);
                        cell->disableCursor(true);
                        cell->disableCurParX(true);
                    }
                    cell->alignProp(true);
                    cell->insert(-1, hor);

                    ((VIEW*)horiz)->insert(-1, cell);
                }
                horiz->reCalcRects(true);
            }
    }
    anchors();
    align();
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

void reCalcRectsView(View* r, bool recalcAll)
{
    if (!r) return;
    for (int i = 0; i < r->count(); i++)
    {
        View* v = r->at(i);
        v->reCalcRects(recalcAll);
    }
    if (!r->rect() || recalcAll) r->setAutoRect();
    r->anchors();
    r->align();
}

void View::reCalcRects(bool recalcAll)
{
    reCalcRectsView(this, recalcAll);
}

RectF View::clientRect() const
{
    View* r = root();
    if (!r) return ERectF;
    RectF client = r->gclient();
    if (!service())
    {
        if (r->table())
        {
            ViewArray va;
            int i = 0, c = r->count(), k = 0;
            va.length(c);
            View** data = va.data();
            for (; i < c; i++)
            {
                View* v = r->at(i);
                if (v->canEvent() && !v->service())
                {
                    *data++ = v;
                    k++;
                }
            }
            va.sysCount(k);
            i = 0;
            int idx = va.find((View*)this);
            while (i < k && va.at(i)->disableCurParY()) i++;
            if (i > 0 && i <= idx) client.a.y = va.at(i - 1)->grect().b.y + 1 + r->interval();
            i = k - 1;
            while (i >= 0 && va.at(i)->disableCurParY()) i--;
            if (i > idx && i < k - 1) client.b.y = va.at(i + 1)->grect().a.y - 1 - r->interval();
        }
        else
        {
            View* r2 = r->root();
            if (r2 && r2->table())
            {
                ViewArray va;
                int i = 0, c = r->count(), k = 0;
                va.length(c);
                View** data = va.data();
                for (; i < c; i++)
                {
                    View* v = r->at(i);
                    if (v->canEvent() && !v->service())
                    {
                        *data++ = v;
                        k++;
                    }
                }
                va.sysCount(k);
                i = 0;
                int idx = va.find((View*)this);
                while (i < k && va.at(i)->disableCurParX()) i++;
                if (i > 0 && i <= idx) client.a.x = va.at(i - 1)->grect().b.x + 1 + r->interval();
                i = k - 1;
                while (i > idx && va.at(i)->disableCurParX()) i--;
                if (i >= idx && i < k - 1) client.b.x = va.at(i + 1)->grect().a.x - 1 - r->interval();
            }
        }
    }
    return client;
}

void View::onMouseDoubleClickInternal()
{
    if (cellMode() && !multiLine())
    {
        if (inEdit())
        {
            enterKey();
            event().handled = true;
        }
        else
        {
            inEdit(true);
            int sc = lcount(0);
            parall(Z_V2F);
            selStart(Z_V2I);
            selEnd(Vector2I(sc, 0));
            event().handled = true;
        }
    }
}

bool View::inAlign() { return window.inAlign(); }
void View::inAlign(bool inAlign) { window.inAlign(inAlign); }

void View::textFind(ustring find, bool fcs, bool frs)
{
    Vector2I pos = selStart();
    if (pos != selEnd()) pos.x++;
    Lines* l = lines();
    if (!l->count()) return;
    if (find == "") return;
    if (!fcs && !frs) find.lower();

    if (pos.x >= lcount(pos.y)) { pos.x = 0; pos.y++; }
    int y = pos.y, x = pos.x, i = 0;
    if (y >= l->count()) { x = 0; y = 0; }

    ustring str;
    if (!fcs && !frs)
    {
        str = *l->at(pos.y);
        str.lower();
    }

    while (true)
    {
        if (frs)
        {
            FindPos p = regexpSearch(*l->at(y), x, find, fcs);
            if (p.a >= 0)
            {
                selStart(Vector2I(p.a, y));
                selEnd(Vector2I(p.b, y));
                scrollTo();
                break;
            }
        }
        else
        {
            int idx = fcs ? l->at(y)->find(find, 0, -1, x) : str.find(find, 0, -1, x);
            if (idx >= 0)
            {
                selStart(Vector2I(idx, y));
                selEnd(Vector2I(idx + find.count(), y));
                scrollTo();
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

void View::textReplace(ustring& find, const ustring& repl, bool fcs, bool frs)
{
    Vector2I pos = selStart();
    Lines* l = lines();
    if (!l->count()) return;
    if (!fcs && !frs) find.lower();
    if (find == repl || find == "") return;

    if (pos.x >= lcount(pos.y)) { pos.x = 0; pos.y++; }
    int y = pos.y, x = pos.x, i = 0;
    if (y >= l->count()) { x = 0; y = 0; }

    ustring str;
    if (!fcs && !frs)
    {
        str = l->at(pos.y)->substr(pos.x, -1);
        str.lower();
    }

    History* h = l->history();
    if (!h)
    {
        h = new History();
        l->history(h);
    }
    l->eventStart(selStart(), selStart(), squareSel(), insertMode());
    while (true)
    {
        if (frs)
        {
            l->operNew(hoSet, y, l->at(y));
            int idx = regexpReplace(*l->at(y), x, -1, find, repl, fcs);
            if (idx >= 0)
            {
                selStart(Vector2I(idx, y));
                selEnd(Vector2I(idx, y));
                scrollTo();
                l->operAfter(l->at(y));
                l->eventEnd(selStart(), selStart(), squareSel(), insertMode());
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
                selStart(Vector2I(idx + repl.count(), y));
                selEnd(Vector2I(idx + repl.count(), y));
                scrollTo();
                l->eventEnd(selStart(), selStart(), squareSel(), insertMode());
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

void View::textReplaceAll(ustring find, const ustring& repl, bool fcs, bool frs)
{
    Vector2I last = selEnd();
    int x0 = last.x;
    Lines* l = lines();
    if (!l->count()) return;
    int from = last.x;
    if (!fcs) find.lower();
    if (find == repl || find == "") return;

    if (x0 >= lcount(last.y)) { x0 = 0; last.y++; }
    int y = last.y, i = 0;
    if (y >= l->count()) { x0 = 0; y = 0; }
    last = { x0, y };

    ustring str;
    if (!frs && !fcs)
    {
        str = *l->at(last.y);
        str.lower();
    }

    History* h = l->history();
    if (!h)
    {
        h = new History();
        l->history(h);
    }
    l->eventStart(selStart(), selStart(), squareSel(), insertMode());
    while (true)
    {
        int to = i >= l->count() ? x0 : l->at(y)->count() - 1;
        if (frs)
        {
            l->operNew(hoSet, y, l->at(y));
            int idx = regexpReplace(*l->at(y), from, to, find, repl, fcs);
            if (idx >= 0)
            {
                selStart(Vector2I(idx, y));
                selEnd(Vector2I(idx, y));
                scrollTo();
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
                selStart(Vector2I(idx + repl.count(), y));
                selEnd(Vector2I(idx + repl.count(), y));
                scrollTo();
                int c = repl.count();
                last.x = idx + c;
                last.y = y;
                from = idx + (c ? c : 1);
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
    selStart(last);
    selEnd(last);
    scrollTo();
    l->eventEnd(selStart(), selStart(), squareSel(), insertMode());
}

size_t getProcessMemoryUsage() {
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize;  // физическая память (можно заменить на PrivateUsage)
    }
    return 0;
}

ImageData* imReplaceAll = new ImageData(rootPath + "Res\\ReplaceAll.png", -1, -1, true);
ImageData* imReplace = new ImageData(rootPath + "Res\\FindReplace.png", -1, -1, true);
ImageData* imFind = new ImageData(rootPath + "Res\\Find.jpg", -1, -1, true);
ImageData* imCheckTrue = new ImageData(rootPath + "Res\\CheckTrue.png", -1, -1, true);
ImageData* imCheckFalse = new ImageData(rootPath + "Res\\CheckFalse.png", -1, -1, true);
ImageData* imList = new ImageData(rootPath + "Res\\List.jpg", -1, -1, true);
ImageData* imUp16x16 = new ImageData(rootPath + "Res\\Up.jpg", 16, 16, true);
ImageData* imClose = new ImageData(rootPath + "Res\\Close1.jpg", -1, -1, true);
ImageData* imFileOpers = new ImageData(rootPath + "Res\\FileOpers.png", -1, -1, true);
ImageData* imExit = new ImageData(rootPath + "Res\\Exit.png", -1, -1, true);
ImageData* imSort = new ImageData(rootPath + "Res\\Sort.jpg", -1, -1, true);
ImageData* imSort1 = new ImageData(rootPath + "Res\\Sort1.png", -1, -1, true);
ImageData* imYes = new ImageData(rootPath + "Res\\Yes.jpg", -1, -1, true);
ImageData* imNo = new ImageData(rootPath + "Res\\No.jpg", -1, -1, true);
ImageData* imCancel = new ImageData(rootPath + "Res\\Cancel.jpg", -1, -1, true);

BEGIN(ItemImage, public View)
protected:
    ImageData* _scaled = nullptr;
public:
    ItemImage(ImageData* image = nullptr);
    virtual Vector2F autoSize() const override;
    virtual void drawBackground() override;
    ItemImage* clone() { return (ItemImage*)View::clone(); }
    virtual void image(ImageData* image);
    virtual ImageData* image() { return View::image(); }
    virtual ~ItemImage() { tagFree(_scaled); }
    virtual bool loadFields(JSONData* data, LS2Array* classes) { tagSet(&_scaled, nullptr); return View::loadFields(data, classes); }
END(ItemImage)

ItemImage::ItemImage(ImageData* image)
{
    this->image(image);
    imageAlign(iaLeftCenter);
    disableScroll(true);
    disableMove(true);
    disableResize(true);
    disableSelect(true);
    disableHProp(true);
    disableVProp(true);
    visible(image);
}

Vector2F ItemImage::autoSize() const
{
    RectF m = margin();
    float s = lineHeight();
    float w = s + m.a.x + m.b.x, h = s + m.a.y + m.b.y;
    return { w, h };
}

void ItemImage::drawBackground()
{
    Vector2F as = autoSize();
    RectF m = margin();
    as -= m.a;
    as -= m.b;
    ImageData* oldImage = View::image();
    tagLink(oldImage);
    if ((!_scaled || _scaled->size() != as) && oldImage)
        tagSet(&_scaled, oldImage->scale(as));
    View::image(_scaled);
    View::drawBackground();
    View::image(oldImage);
    tagFree(oldImage);
}

void ItemImage::image(ImageData* image)
{
    if (image != _image)
    {
        View::image(image);
        tagSet(&_scaled, nullptr);
    }
    visible(image);
}

BEGIN(ListButton, public ItemImage)
public:
    ListButton(View* list = nullptr, View* context = nullptr);
    virtual void onMouseLeftPressedInternal() override;
    virtual void item(View* item) override;
    virtual View* item() const override { return ItemImage::item(); }
    virtual View* context() const override { return ItemImage::context(); }
    virtual void context(View* context) override { ItemImage::context(context); if (item()) item()->context(context); }
    View* context() { return ItemImage::context(); }
END(ListButton)

ListButton::ListButton(View* list, View* context) : ItemImage(imList)
{
    name("ListButton");
    if (list) list->context(context);
    item(list);
}

void ListButton::onMouseLeftPressedInternal()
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

void ListButton::item(View* item)
{
    ItemImage::item(item);
    if (item)
    {
        item->beforeRemove();
        item->visible(false);
        item->context(context());
    }
}

BEGIN(Console, public View)
public:
    Console(float w = -1, float h = -1, Lines* lines = nullptr);
    Console* clone() const { return (Console*)View::clone(); }
END(Console)

Console::Console(float w, float h, Lines* lines)
{
    if (w >= 0 && h >= 0) rect(0, 0, w - 1, h - 1);
    disableMove(true);
    disableResize(false);
    if (!lines) lines = new Lines("");
    value(new DataTag(lines, deText));
    editView(true);
    multiLine(true);
    highlighting(true);
    name("Console");
    style(&gradStyle);
    showGradient(true);
    showActiveGround(false);
}

BEGIN(VGroup, public View)
public:
    VGroup(float w = -1, float h = -1);
    VGroup* clone() const { return (VGroup*)View::clone(); }
END(VGroup)

VGroup::VGroup(float w, float h)
{
    style(&grayGradStyle);
    if (w >= 0 && h >= 0) rect(0, 0, w - 1, h - 1);
    borderStyle(bsConcave);
    showGradient(true);
    disableScroll(true);
    disableMove(true);
    disableSelect(true);
    disableResizeL(true);
    disableResizeR(true);
    container(true);
    alignHoriz(false);
    alignProp(true);
    showActiveGround(false);
    name("VGroup");
}

BEGIN(HGroup, public View)
public:
    HGroup(float w = -1, float h = -1);
    HGroup* clone() const { return (HGroup*)View::clone(); }
END(HGroup)

HGroup::HGroup(float w, float h)
{
    style(&grayGradStyle);
    if (w >= 0 && h >= 0) rect(RectF(0, 0, w - 1, h - 1));
    borderStyle(bsConcave);
    showGradient(true);
    disableScroll(true);
    disableMove(true);
    disableSelect(true);
    disableResizeT(true);
    disableResizeB(true);
    borderStyle(bsNone);
    container(true);
    alignHoriz(true);
    alignProp(true);
    showActiveGround(false);
    name("HGroup");
}

BEGIN(Button, public View)
protected:
    EventPtr _onClick;
public:
    Button(ImageData* image = nullptr, ustring caption = "", EventPtr onClick = nullptr, View* context = nullptr);
public:
    virtual View* pict() const { return at(0); }
    virtual View* text() const { return at(1); }
    virtual ImageData* picture() const { return pict()->image(); }
    virtual void picture(ImageData* image) { pict()->visible(image); pict()->image(image); }
    virtual ustring caption() const { return text()->value()->asString(); }
    virtual void caption(ustring* caption) { return text()->value(new DataTag(new Lines(caption), deText)); }
    EventPtr onClick() const { return _onClick; }
    void onClick(EventPtr onClick) { _onClick = onClick; }
    Button* clone() const { return (Button*)View::clone(); }
public:
    virtual void onMouseLeftPressedInternal() override;
    virtual void onMouseLeftReleasedInternal() override;
    virtual void onKeyPressedInternal() override;
    virtual void onKeyReleasedInternal() override;
    virtual void onMouseLeaveInternal() override;
END(Button)

Button::Button(ImageData* image, ustring caption, EventPtr onClick, View* context)
{
    style(&menuGradStyle);
    showGradient(true);
    disableScroll(true);
    disableMove(true);
    disableResize(true);
    disableSelect(true);
    disableHProp(true);
    disableVProp(true);
    container(true);
    alignHoriz(true);
    alignBorder(true);
    borderStyle(bsConvex);
    name("Button");
    showActiveGround(true);
    this->context(context);

    View* p = new ItemImage(image);
    View* t = new LineEdit(-1, caption);

    t->readOnly(true);
    p->showDisableGround(false);
    t->showDisableGround(false);
    p->style(&transpStyle);
    t->style(&transpStyle);

    t->borderStyle(bsNone);
    t->name("ButtonText");
    t->enabled(false);

    p->borderStyle(bsNone);
    p->name("ButonPict");
    p->enabled(false);

    VIEW::insert(-1, p);
    VIEW::insert(-1, t);

    _onClick = onClick;
}

void Button::onMouseLeftPressedInternal()
{
    if (root()) root()->value()->setValue(index(), deInt);
    borderStyle(bsConcave);
    event().handled = true;
}

void Button::onMouseLeftReleasedInternal()
{
    borderStyle(bsConvex);
    event().handled = true;
    if (onClick()) onClick()(this);
}

void Button::onKeyPressedInternal()
{
    Event& e = event();
    if (e.key == GLFW_KEY_ENTER) onMouseLeftPressedInternal();
    else View::onKeyPressedInternal();
}

void Button::onKeyReleasedInternal()
{
    Event& e = event();
    if (e.key == GLFW_KEY_ENTER) onMouseLeftReleasedInternal();
    else View::onKeyReleasedInternal();
}

void Button::onMouseLeaveInternal()
{
    borderStyle(bsConvex);
}

BEGIN(ButtonM, public Button)
public:
    ButtonM(ImageData* image = nullptr, ustring caption = "", EventPtr onClick = nullptr, View* context = nullptr) : Button(image, caption, onClick, context) {}
    virtual void onMouseEnterInternal() override { active(true); }
END(ButtonM)

BEGIN(MenuItem, public Button)
public:
    MenuItem(ImageData* image = nullptr, ustring caption = "", EventPtr onClick = nullptr, View* item = nullptr, View* context = nullptr);
    MenuItem* clone() const { return (MenuItem*)VIEW::clone(); }
    virtual void onEnterInternal() override;
    virtual void checkContext();
    virtual void onMouseLeftPressedInternal() override;
    virtual void onMouseLeftReleasedInternal() override { event().handled = true; }
    virtual void onKeyPressedInternal();
    virtual void onMouseEnterInternal() override { active(true); onEnterInternal(); }
    virtual void onMouseLeaveInternal() override {}
    MenuItem* clone() { return (MenuItem*)View::clone(); }
END(MenuItem)

MenuItem::MenuItem(ImageData* image, ustring caption, EventPtr onClick, View* item, View* context) : Button(image, caption, onClick, context)
{
    borderStyle(bsNone);
    _item = nullptr;
    tagSet(&_item, item);
    name("MenuItem");
    showActiveGround(true);
}

void MenuItem::checkContext()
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
        View* r = c->root();
        ItemImage* im = dynamic_cast<ItemImage*>(r->at(0));
        if (r && im)
        {
            ImageData* id = picture();
            im->image(id);
            r->align();
        }
        c->active(true);
        main()->setInvisibleTempWindows(nullptr);
    }
}
void MenuItem::onMouseLeftPressedInternal()
{
    checkContext();
    Event& e = event();
    if (onClick()) onClick()(this);
    View::onMouseLeftPressedInternal();
    if (item() && !item()->visible()) onMouseEnterInternal();
    e.handled = true;
}

void MenuItem::onKeyPressedInternal()
{
    Event& e = event();
    if (e.key == GLFW_KEY_ENTER)
    {
        checkContext();
        if (onClick()) onClick()(this);
    }
    else View::onKeyPressedInternal();
}

BEGIN(HButtonGroup, public HGroup)
public:
    HButtonGroup(bool tempWindow = false, View* context = nullptr);
    HButtonGroup* clone() const { return (HButtonGroup*)View::clone(); }
END(HButtonGroup)

HButtonGroup::HButtonGroup(bool tempWindow, View* context) : HGroup(-1, -1)
{
    interval(10);
    disableVProp(true);
    disableResizeL(true);
    disableResizeR(true);
    name("HButtonGroup");
    this->tempWindow(tempWindow);
    this->context(context);
}

BEGIN(VButtonGroup, public VGroup)
public:
    VButtonGroup(bool tempWindow = true, View* context = nullptr);
    VButtonGroup* clone() const { return (VButtonGroup*)View::clone(); }
END(VButtonGroup)

VButtonGroup::VButtonGroup(bool tempWindow, View* context) : VGroup(-1, -1)
{
    interval(1);
    alignBorder(true);
    name("VButtonGroup");
    disableResizeB(true);
    disableResizeT(true);
    this->tempWindow(tempWindow);
    this->context(context);
}

void MenuItem::onEnterInternal()
{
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
        item->reCalcRects(true);
        item->moveRect(p);
        item->context(getContext());
        window.mouseChange();
    }
    else main()->setInvisibleTempWindows(this);
}

BEGIN(LineEditList, public HButtonGroup)
public:
    LineEditList(float w = -1, MenuItem* item = nullptr, View* list = nullptr);
public:
    virtual View* pict() const { return at(0); }
    virtual View* text() const { return at(1); }
    virtual ImageData* picture() const { return pict()->image(); }
    virtual void picture(ImageData* image) { pict()->image(image); }
    virtual ustring caption() const { return text()->value()->asString(); }
    virtual void caption(ustring* caption) { return text()->value(new DataTag(new Lines(caption), deText)); }
    LineEditList* clone() const { return (LineEditList*)HButtonGroup::clone(); }
END(LineEditList)

LineEditList::LineEditList(float w, MenuItem* item, View* list)
{
    disableScroll(true);
    disableMove(true);
    disableResize(true);
    disableSelect(true);
    disableVProp(true);
    container(true);
    alignHoriz(true);
    alignBorder(true);
    borderStyle(bsConvex);
    name("LineEditList");
    showActiveGround(true);

    View* t = new LineEdit(-1, item ? item->caption() : sEmpty);
    View* p = new ListButton(list);
    if (w >= 0)
    {
        RectF m = margin();
        rect(0, 0, w - 1, lineHeight() + m.a.y + m.b.y);
    }

    p->context(t);

    View* im = new ItemImage;
    im->borderStyle(bsNone);
    im->enabled(false);
    im->image(item ? item->picture() : nullptr);

    View::insert(-1, im);
    View::insert(-1, t);
    View::insert(-1, p);

    p->showDisableGround(false);
    t->showDisableGround(false);
    p->style(&transpStyle);
    t->style(&transpStyle);

    t->borderStyle(bsNone);
    t->name("LineEditText");

    p->borderStyle(bsNone);
    p->name("LineEditPict");

    style(&transpStyle);
}

BEGIN(Checker, public ItemImage)
public:
    Checker(bool check = false);
    virtual void drawBackground() override { image(check() ? imCheckTrue : imCheckFalse); ItemImage::drawBackground(); }
    virtual void onMouseLeftPressedInternal() override { check(!check()); event().handled = true; }
    virtual void onKeyPressedInternal() override;
    virtual Vector2F autoSize() const override { RectF m = margin(); return ItemImage::autoSize() + m.a + m.b; }
    virtual bool check() const { return _value ? _value->asBool() : false; }
    virtual void check(bool check) { value()->setValue(check, deBool); }
    Checker* clone() const { return (Checker*)View::clone(); }
END(Checker)

Checker::Checker(bool check)
{
    showActiveGround(true);
    alignBorder(false);
    name("Checker");
    value(new DataTag((double)check, deBool));
    image(imCheckFalse);
}

void Checker::onKeyPressedInternal()
{
    Event& e = event();
    if (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_SPACE) onMouseLeftPressed();
    else View::onKeyPressedInternal();
}

BEGIN(CheckText, public View)
public:
    CheckText(ustring caption = "", bool check = false, bool dir = true, RGBAColor color = Transp);
    virtual void onMouseDoubleClickInternal() override { }
    virtual void onMouseLeftPressedInternal() override { pict()->onMouseLeftPressedInternal(); event().handled = true; }
    virtual void onKeyPressedInternal() override;
public:
    virtual Checker* pict() const { if (dynamic_cast<Checker*>(at(0))) return (Checker*)at(0); return (Checker*)at(1); }
    virtual View* text() const { if (dynamic_cast<Checker*>(at(0))) return (Checker*)at(1); return (Checker*)at(0); }
    virtual ustring caption() const { return text()->value()->asString(); }
    virtual void caption(ustring* caption) { return text()->value(new DataTag(new Lines(caption), deText)); }
    virtual bool check() const { return pict()->check(); }
    virtual void check(bool check) { pict()->check(check); }
    CheckText* clone() { return (CheckText*)View::clone(); }
END(CheckText)

CheckText::CheckText(ustring caption, bool check, bool dir, RGBAColor color) : View()
{
    showGradient(true);
    disableScroll(true);
    disableMove(true);
    disableResize(true);
    disableSelect(true);
    disableVProp(true);
    container(true);
    alignHoriz(true);
    alignBorder(false);
    borderStyle(bsNone);
    showActiveGround(true);
    name("CheckText");

    Checker* p = new Checker;
    View* t = new LineEdit(-1, caption);
    p->showDisableGround(false);
    t->showDisableGround(false);

    p->style(&transpStyle);
    t->style(&transpStyle);

    t->borderStyle(bsNone);
    t->enabled(false);

    p->borderStyle(bsNone);
    p->check(check);
    p->enabled(false);

    if (dir) { View::insert(-1, p); View::insert(-1, t); }
    else { View::insert(-1, t); View::insert(-1, p); }

    style(&transpStyle);
}

void CheckText::onKeyPressedInternal()
{
    Event& e = event();
    if (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_SPACE) onMouseLeftPressed();
    else View::onKeyPressedInternal();
}

ImageData* imStone = new ImageData(rootPath + "Res\\Texture 1.jpg");
ImageData* imStone1 = new ImageData(rootPath + "Res\\Texture 2.jpg");
ImageData* imStone2 = new ImageData(rootPath + "Res\\Texture 3.jpg");

void onReplaceAllClick(View*);
void onReplaceClick(View*);
void onFindClick(View*);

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

void onFindClick(View*);
void onReplaceClick(View*);
void onReplaceAllClick(View*);
void onCloseGroupFind(View*);

BEGIN(GroupFind, public VGroup)
public:
    GroupFind();

    virtual RectF rect() const override;
    virtual void rect(const RectF& r) override { View::rect(r); }
    void rect(float x0, float y0, float x1, float y1) { View::rect(x0, y0, x1, y1); }

    View* find() { return at(0); }
    View* replace() { return at(1); }
    View* caseSensitive() { return dynamic_cast<CheckText*>(at(2)); }
    View* regular() { return dynamic_cast<CheckText*>(at(3)); }

    ustring textF() { View* f = find(); return f && f->value() ? f->value()->asString() : ""; }
    ustring textR() { View* r = replace(); return r && r->value() ? r->value()->asString() : ""; }

    bool flagCS() { View* cs = caseSensitive(); return cs ? ((CheckText*)cs)->check() : false; }
    bool flagReg() { View* rs = regular(); return rs ? ((CheckText*)rs)->check() : false; }
END(GroupFind)

GroupFind::GroupFind()
{
    visible(false);
    disableResize(true);
    disableMove(true);
    disableScroll(true);
    style(&gradStyle);
    showGradient(true);

    LineEdit* textFind = new LineEdit(-1, "");
    textFind->name("find");
    textFind->disableHProp(false);
    LineEdit* textReplace = new LineEdit(-1, "");
    textFind->name("replace");
    textReplace->disableHProp(false);
    Button* buttonFind = new Button(imFind, "Find", onFindClick);

    ustring s = buttonFind->text()->value()->asString();

    Button* buttonReplace = new Button(imReplace, "Replace", onReplaceClick);
    Button* buttonReplaceAll = new Button(imReplaceAll, "Replace all", onReplaceAllClick);
    Button* buttonClose = new Button(imClose, "Close", onCloseGroupFind);
    HButtonGroup* buttons = new HButtonGroup;
    buttons->zeroMargin();
    buttons->interval(3);
    buttons->activeCircle(true);

    ((VIEW*)buttons)->insert(-1, buttonFind);
    ((VIEW*)buttons)->insert(-1, buttonReplace);
    ((VIEW*)buttons)->insert(-1, buttonReplaceAll);
    ((VIEW*)buttons)->insert(-1, buttonClose);
    CheckText* caseSensitive = new CheckText("Case sensitive", false, true);
    CheckText* regular = new CheckText("Regular expressions", false, true);

    alignBorder(true);
    interval(3);
    borderStyle(bsConcave);

    VIEW::insert(-1, textFind);
    VIEW::insert(-1, textReplace);
    VIEW::insert(-1, caseSensitive);
    VIEW::insert(-1, regular);
    VIEW::insert(-1, buttons);

    showShadow(true);
}

RectF GroupFind::rect() const
{
    View* r = root();
    if (!r) return ERectF;
    RectF c = r->client() - r->rect().a - r->parall();
    return RectF(c.b.x - _rect.w() + 1, 0, c.b.x, _rect.h() - 1);
}

GroupFind* View::groupFind()
{
    for (int i = 0, c = count(); i < c; i++)
    {
        View* v = at(i);
        if (dynamic_cast<GroupFind*>(v)) return (GroupFind*)v;
    }
    return nullptr;
}

void View::textReplaceAll()
{
    GroupFind* r2 = groupFind();
    if (!r2) return;
    ustring text = r2->textF();
    ustring repl = r2->textR();
    bool fcs = r2->flagCS();
    bool frs = r2->flagReg();
    View* edit = r2->root();
    if (!edit || !edit->multiLine()) return;
    edit->textReplaceAll(text, repl, fcs, frs);
}

void View::textReplace()
{
    GroupFind* r2 = groupFind();
    if (!r2) return;
    ustring text = r2->textF();
    ustring repl = r2->textR();
    bool fcs = r2->flagCS();
    bool frs = r2->flagReg();
    View* edit = r2->root();
    if (!edit || !edit->multiLine()) return;
    edit->textReplace(text, repl, fcs, frs);
}

void View::textFind()
{
    GroupFind* r2 = groupFind();
    ustring text = r2->textF();
    if (!r2) return;
    bool fcs = r2->flagCS();
    bool frs = r2->flagReg();
    View* edit = r2->root();
    if (!edit || !edit->multiLine()) return;
    edit->textFind(text, fcs, frs);
}

void onFindClick(View* btn)
{
    View* r = btn->root();
    if (!r) return;
    GroupFind* r2 = dynamic_cast<GroupFind*>(r->root());
    if (!r2) return;
    View* edit = r2->root();
    if (!edit || !edit->multiLine()) return;
    edit->textFind();
}

void onReplaceClick(View* btn)
{
    View* r = btn->root();
    if (!r) return;
    GroupFind* r2 = dynamic_cast<GroupFind*>(r->root());
    if (!r2) return;
    View* edit = r2->root();
    if (!edit || !edit->multiLine()) return;
    edit->textReplace();
}

void onReplaceAllClick(View* btn)
{
    View* r = btn->root();
    if (!r) return;
    GroupFind* r2 = dynamic_cast<GroupFind*>(r->root());
    if (!r2) return;
    View* edit = r2->root();
    if (!edit || !edit->multiLine()) return;
    edit->textReplaceAll();
}

void onCloseGroupFind(View* btn)
{
    View* r = btn->root();
    if (!r) return;
    GroupFind* r2 = dynamic_cast<GroupFind*>(r->root());
    if (!r2) return;
    r2->beforeRemove();
    r2->visible(false);
}

bool flOnExit = false;
void onExit(View*)
{
    flOnExit = true;
}

void GLWindow::mainInit()
{
    _main = new View(1.0f, 1.0f, _width - 1.0f, _height - 1.0f);
    _main->zeroMargin();
    _main->showGradient(false);
    _main->disableResize(true);
    _main->disableScroll(true);
    _main->disableMove(true);
    _main->disableSelect(true);
    _main->disableParallX(true);
    _main->disableParallY(true);
    _main->disableGroup(false);
    _main->container(true);
    _main->alignHoriz(false);
    _main->alignProp(true);
    _main->activeCircle(true);
    _main->name("main");
    tagLink(_main);
}

void View::onKeyPressedInternal()
{
    Event& e = event();
    if (editView())
    {
        if (inEdit())
        {
            lines();
            if (value()->type() != deBool)
                switch (e.key)
                {
                case GLFW_KEY_A:
                    aKey();
                    break;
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
            e.handled = r ? r->activeNext(-1, 1, !window.shift()) : false;
            if (e.handled) return;
        }

        switch (e.key)
        {
        case GLFW_KEY_RIGHT:
            r = root();
            if (r)
            {
                if (!r->container() || r->container() && r->alignHoriz()) e.handled = r->activeNext(-1, 1, true);
                if (!e.handled) e.handled = activeNextString(1, true);
            }
            break;
        case GLFW_KEY_LEFT:
            r = root();
            if (r)
            {
                if (!r->container() || r->container() && r->alignHoriz()) e.handled = r->activeNext(-1, 1, false);
                if (!e.handled) e.handled = activeNextString(1, false);
            }
            break;
        case GLFW_KEY_DOWN:
            r = root();
            if (r)
            {
                if (!r->container() || r->container() && !r->alignHoriz()) e.handled = r->activeNext(-1, 1, true);
                if (!e.handled) e.handled = activeNextString(1, true);
            }
            break;
        case GLFW_KEY_UP:
            r = root();
            if (r)
            {
                if (!r->container() || r->container() && !r->alignHoriz()) e.handled = r->activeNext(-1, 1, false);
                if (!e.handled) e.handled = activeNextString(1, false);
            }
            break;
        case GLFW_KEY_HOME:
        {
            View* table;
            if (table = tableCell())
            {
                if (table)
                {
                    View* column = table->activeNext(0, 0);
                    if (column)
                    {
                        View* v = column->activeNext(window.control() ? 0 : index(), 0);
                        e.handled = v && v != this;
                    }
                }
            }
            else if (!window.control())
            {
                r = root();
                if (r && r->count() && !e.handled)
                {
                    View* v = r->activeNext(0, 0);
                    e.handled = v && v != this;
                }
            }
            break;
        }
        case GLFW_KEY_END:
        {
            View* table;
            if (table = tableCell())
            {
                if (table && table->count())
                {
                    View* column = table->activeNext(table->count() - 1, 0);
                    if (column)
                    {
                        View* v = column->activeNext(window.control() ? root()->count() - 1 : index(), 0);
                        e.handled = v && v != this;
                    }
                }
            }
            else if (!window.control())
            {
                r = root();
                if (r && r->count() && !e.handled)
                {
                    View* v = r->activeNext(r->count() - 1, 0);
                    e.handled = v && v != this;
                }
            }
            break;
        }
        case GLFW_KEY_ESCAPE:
            if (multiLine())
            {
                View* v = groupFind();
                if (v) v->visible(false);
            }
            break;
        case GLFW_KEY_F:
            if (window.control() && multiLine())
            {
                View* gf = groupFind();
                if (gf)
                {
                    bool v = gf->visible();
                    if (v) gf->beforeRemove();
                    gf->visible(!v);
                    View* f = ((GroupFind*)gf)->find();
                    if (f && gf->visible()) f->active(true);
                }
                e.handled = true;
            }
            break;
        case GLFW_KEY_F3:
            if (multiLine())
            {
                textFind();
                e.handled = true;
            }
            break;
        case GLFW_KEY_F4:
            if (multiLine())
            {
                if (window.control()) textReplaceAll(); else textReplace();
                e.handled = true;
            }
            break;
        }
    }
    if (!e.handled && !multiLine() && value()) value()->validate();
}

BEGIN(Separator, public View)
public:
    Separator();
public:
    virtual void drawBorder() override;
    virtual Vector2F autoSize() const override;
END(Separator)

Separator::Separator()
{
    disableScroll(true);
    disableMove(true);
    disableResize(true);
    disableGroup(true);
    style(&transpStyle);
    borderStyle(bsNone);
}

void Separator::drawBorder()
{
    View* r = root();
    RectF g = gclient();
    if (!g || !r) return;
    View::drawBorder();

    RGBAColor color = style()->color(clBackGround) == Transp ? r->style()->color(clBackGround) : style()->color(clBackGround);

    // Коэффициенты затемнения
    float darken0 = 0.95f;  // для color0 (среднее затемнение)
    float darken1 = 0.65f;  // для color1 (сильное затемнение)

    // Создаем затемненные цвета, сохраняя пропорции
    RGBAColor color0 = color * darken0;
    RGBAColor color1 = color * darken1;

    if (r->alignHoriz())
    {
        float x0 = g.x0 + (g.x1 - g.x0) / 2;
        window.drawLine(x0 - 1, g.y0, x0 - 1, g.y1, color0);
        window.drawLine(x0, g.y0, x0, g.y1, color1);
        window.drawLine(x0 + 1, g.y0, x0 + 1, g.y1, color0);
    }
    else
    {
        float y0 = g.y0 + (g.y1 - g.y0) / 2;
        window.drawLine(g.x0, y0 - 1, g.x1, y0 - 1, color0);
        window.drawLine(g.x0, y0, g.x1, y0, color1);
        window.drawLine(g.x0, y0 + 1, g.x1, y0 + 1, color0);
    }
}

Vector2F Separator::autoSize() const
{
    RectF m = margin();
    float h = lineHeight();
    return { m.a.x + m.b.x + h, m.a.y + m.b.y + h };
}

ustring getExt(const ustring& path)
{
    int i = path.count() - 1;
    for (; i >= 0; i--)
    {
        Uint32 s = path.at(i);
        if (s != '\\' && s != '/') break;
    }
    ustring res;
    for (; i >= 0; i--)
    {
        Uint32 s = path.at(i);
        if (s == '.') return res;
        res.insert(0, s);
    }
    return ustring();
}

static ustring currDir;
int compareDirsP(ustring* const& p1, ustring* const& p2)
{
    ustring path1 = p1->lowerTo();
    ustring path2 = p2->lowerTo();
    if (path1 == "..") return -1;
    bool isDir1 = isDir(currDir + path1);
    bool isDir2 = isDir(currDir + path2);
    if (isDir1 != isDir2) return isDir1 ? -1 : 1;
    return path1.compare(path2);
CFE(compareDirsP)

int compareNamesP(ustring* const& p1, ustring* const& p2)
{
    ustring path1 = p1->lowerTo();
    ustring path2 = p2->lowerTo();
    if (path1 == "..") return -1;
    return path1.compare(path2);
CFE(compareNamesP)

int compareExtP(ustring* const& p1, ustring* const& p2)
{
    ustring path1 = p1->lowerTo();
    ustring path2 = p2->lowerTo();
    if (path1 == "..") return -1;
    bool isDir1 = isDir(currDir + path1);
    bool isDir2 = isDir(currDir + path2);
    if (isDir1 != isDir2) return isDir1 ? -1 : 1;
    if (!isDir1)
    {
        ustring ext1 = getExt(path1);
        ustring ext2 = getExt(path2);
        if (ext1 != ext2) return ext1.compare(ext2);
    }
    return path1.compare(path2);
CFE(compareExtP)

int compareDirsM(ustring* const& p1, ustring* const& p2)
{
    ustring path1 = p1->lowerTo();
    ustring path2 = p2->lowerTo();
    if (path1 == "..") return -1;
    bool isDir1 = isDir(currDir + path1);
    bool isDir2 = isDir(currDir + path2);
    if (isDir1 != isDir2) return isDir1 ? -1 : 1;
    return -path1.compare(path2);
CFE(compareDirsM)

int compareNamesM(ustring* const& p1, ustring* const& p2)
{
    ustring path1 = p1->lowerTo();
    ustring path2 = p2->lowerTo();
    if (path1 == "..") return -1;
    return -path1.compare(path2);
CFE(compareNamesM)

int compareExtM(ustring* const& p1, ustring* const& p2)
{
    ustring path1 = p1->lowerTo();
    ustring path2 = p2->lowerTo();
    if (path1 == "..") return -1;
    bool isDir1 = isDir(currDir + path1);
    bool isDir2 = isDir(currDir + path2);
    if (isDir1 != isDir2) return isDir1 ? -1 : 1;
    if (!isDir1)
    {
        ustring ext1 = getExt(path1);
        ustring ext2 = getExt(path2);
        if (ext1 != ext2) return -ext1.compare(ext2);
    }
    return path1.compare(path2);
CFE(compareExtM)

BEGIN(YesNoCancel, public VButtonGroup)
public:
    YesNoCancel(Lines *msg = nullptr, DataTag *value = nullptr);
    virtual void rect(const RectF & r) override { VButtonGroup::rect(r); }
    virtual RectF rect() const override;
    virtual bool yes() { return value()->asInt() == 0; }
    virtual bool no() { return value()->asInt() == 1; }
    virtual bool cancel() { return value()->asInt() == 2; }
    virtual bool choiced() { return value()->asInt() >= 0; }
    virtual void clearRes() { value()->setValue(-1, deInt); };
END(YesNoCancel)

YesNoCancel::YesNoCancel(Lines* msg, DataTag* value)
{
    tempWindow(false);
    borderStyle(bsConcave);
    name("dialog");
    topWindow(true);
    disableAlign(true);
    if (!value) value = new DataTag(-1, deInt);
    value->setValue(-1, deInt);
    this->value(value);
    Console* console = new Console(200, 50);
    console->readOnly(true);
    console->value(new DataTag(msg));
    console->style(&menuGradStyle);
    console->disableEOLn(true);
    HButtonGroup* buttons = new HButtonGroup;
    buttons->value(value);
    Button* yes = new ButtonM(imYes, "Yes");
    Button* no = new ButtonM(imNo, "No");
    Button* cancel = new ButtonM(imCancel, "Cancel");
    buttons->insert(-1, yes);
    buttons->insert(-1, no);
    buttons->insert(-1, cancel);
    insert(-1, console);
    insert(-1, buttons);
    showShadow(true);
    modal(true);
}

RectF YesNoCancel::rect() const
{
    View* v = root();
    if (!v) return _rect;
    RectF r = v->rect() - v->parall() - v->rect().a;
    Vector2F s = _rect.s() - 1;
    RectF res(
        std::round((r.x0 + r.x1 - s.x) / 2),
        std::round((r.y0 + r.y1 - s.y) / 2),
        std::round((r.x0 + r.x1 + s.x) / 2),
        std::round((r.y0 + r.y1 + s.y) / 2));
    return res;
}

BEGIN(Edit, public View)
public:
    static constexpr float imageSize = 16;
    static constexpr float dx = 5;
protected:
    Lines* _origin = nullptr;
    ustring _currDir;
    bool _wasDblClicked = false;
public:
    Edit(float w = -1, float h = -1, ustring dir = "", Console* console = nullptr);
    virtual ~Edit() { tagFree(_origin); }

    virtual void sort(Lines::Compare cmp);

    virtual void drawBefore() override;
    virtual void onMouseDoubleClickInternal() override { enterKey(); }
    virtual void onKeyPressedInternal() override;
    virtual void enterKey() override;
    virtual void onMouseRightPressedInternal() override;

    virtual void rename();
    virtual void loadFromFile(const ustring& path);
    virtual ustring currName();

    virtual void saveDir(const ustring& path);
    virtual void loadDir(const ustring& path);
    
    Edit* clone() const { return (Edit*)View::clone(); }
    virtual void copyFields(const void* ptr) override;
    virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
    virtual bool loadFields(JSONData* data, LS2Array* classes);

    ustring currDir() { return _currDir; }
    Lines* origin() { return _origin; }
    virtual bool isSaved();
    virtual YesNoCancel* dialog() { return dynamic_cast<YesNoCancel*>(at(0)); }
    virtual bool checkSaved();
    virtual void onTickInternal() override;
END(Edit)

bool Edit::isSaved()
{
    Lines* l = lines();
    if (!_origin || !l) return true;
    for (int i = 0, c = _origin->count(); i < c; i++)
        if (*_origin->at(i) != *l->at(i)) return false;
    return true;
}

void Edit::sort(Lines::Compare cmp)
{
    Lines* oldOrigin = _origin;
    Lines* newOrigin = new Lines;
    Lines* oldEdit = lines();
    Lines* newEdit = new Lines;
    int c = oldOrigin->count();
    newOrigin->cmpFunc(cmp);
    ::currDir = _currDir;
    for (int i = 0; i < c; i++)
    {
        ustring* curr = oldOrigin->at(i);
        int idx = newOrigin->indexSort(curr);
        if (idx < 0) idx = ~idx;
        newOrigin->insert(idx, curr);

        curr = oldEdit->at(i);
        newEdit->insert(idx, curr);
    }
    tagSet(&_origin, newOrigin);
    value(new DataTag(newEdit));
}

Edit::Edit(float w, float h, ustring dir, Console* console)
{
    this->console(console);
    value(new DataTag(new Lines));
    if (w > 0 && h > 0) _rect = RectF(0, 0, w - 1, h - 1);
    name("Edit");
    disableMove(true);
    editView(true);
    multiLine(true);
    highlighting(true);
    canChangeComposition(false);
    showGradient(true);
    style(&gradStyle);
    disableActiveLines(false);
    loadFromFile(dir != "" ? dir : getDir());
    RectF m = margin();
    m.a.x = dx + imageSize + dx;
    margin(m);
    editGrid(true);
    interval(1);
    YesNoCancel* dialog = new YesNoCancel(new Lines({ "Changes was not saved.", "Save?" }));
    dialog->visible(false);
    insert(-1, dialog);
}

void Edit::drawBefore()
{
    RectF r = grect();
    RectF c = gclient();
    drawGradient(RectF(r.a.x + 2, c.a.y, c.a.x - 2, c.b.y), RGBAColor(55, 30, 55), RGBAColor(255, 230, 255), true);
    int lc = _origin ? _origin->count() : 0;
    ustring path = getDir();
    ImageData* im;
    c -= r.a;
    float x0 = c.a.x, y0 = c.a.y, y1 = c.b.y, pary = parall().y, y = pary, h = lineHeight() + interval();
    int k = (int)(-pary / h);
    y += h * k;
    for (int i = k; i < lc; i++)
    {
        ustring name = _origin ? *_origin->at(i) : "";
        if (name == "..")
        {
            RectF rr(dx, y + y0, dx + h - 1, y + y0 + h - 1);
            window.drawRect(rr + r.a, Black);
            drawTesseract(rr);
        }
        else if (readOnly())
        {
            if (name.count() == 1) name += ":\\";
            im = iconCache.getIcon(name);
            drawImage(im, Vector2F(dx, y + y0), iaLeftTop, 255U, 0, 0.1F, r);
        }
        else
        {
            im = iconCache.getIcon(path + name);
            drawImage(im, Vector2F(dx, y + y0), iaLeftTop, 255U, 0, 0.1F, r);
        }
        y += h;
        if (y > y1) break;
    }
}

void Edit::onKeyPressedInternal()
{
    Event& e = event();
    if (e.key == GLFW_KEY_R && window.control() || e.key == GLFW_KEY_F5)
    {
        _currDir = "";
        loadFromFile(readOnly() ? "*" : getDir());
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

ustring Edit::currName()
{
    int i = selEnd().y;
    ustring s = _origin && _origin->at(i) ? *_origin->at(i) : "";
    return s;
}

bool Edit::checkSaved()
{
    if (!isSaved())
    {
        YesNoCancel* d = dialog();
        d->visible(true);
        d->active(true);
        window.modal(true);
        return false;
    }
    return true;
}

void Edit::onTickInternal()
{
    YesNoCancel* d = dialog();
    if (d->yes())
    {
        d->visible(false);
        d->clearRes();
        window.modal(false);
        rename();
        ustring old = _currDir;
        ustring name = currName();
        if (old.count() == 3 && name == "..") loadFromFile("*");
        else loadFromFile(old + name);
    }
    else if (d->no())
    {
        d->visible(false);
        d->clearRes();
        window.modal(false);
        ustring old = _currDir;
        ustring name = currName();
        if (old.count() == 3 && name == "..") loadFromFile("*");
        else loadFromFile(old + name);
    }
    else if (d->cancel())
    {
        d->visible(false);
        d->clearRes();
        window.modal(false);
    }
}

void Edit::enterKey()
{
    int i = selEnd().y;
    Lines* l = lines();
    if (i >= 0 && i < l->count())
    {
        ustring old = _currDir;
        ustring name = currName();

        if (old.count() == 3 && name == "..")
        {
            if (!checkSaved()) return;
            loadFromFile("*");
            return;
        }

        if (_currDir == "*")
        {
            loadFromFile(name + ":\\");
            return;
        }

        ustring curr = old + name;
        if (isDir(curr))
        {
            if (!checkSaved()) return;
            loadFromFile(curr);
            if (name == "..")
            {
                ustring file = getLastPartWithExtension(old);
                int idx = lines()->find(&file);
                if (idx >= 0) _selStart.y = _selEnd.y = idx;
                scrollTo();
            }
        }
        else
        {
            string utf8 = name.utf8();
            int wide_size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, NULL, 0);

            if (wide_size != 0)
            {
                std::wstring wide_str(wide_size, L'\0');
                MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &wide_str[0], wide_size);
                ShellExecuteW(NULL, L"open", wide_str.c_str(), NULL, NULL, SW_SHOWNORMAL);
            }
        }
    }
    event().handled = true;
}

void Edit::rename()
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

void Edit::loadFromFile(const ustring& path)
{
    ustring dir = getDir();
    if (path == _currDir && dir == _currDir) return;
    Lines::Compare* cmp = _origin ? _origin->cmpFunc() : compareDirsP;
    if (!cmp) cmp = compareDirsP;
    View* g = context();
    if (g)
    {
        g->beforeRemove();
        context(nullptr);
    }
    Lines* l = new Lines();
    if (path == "*")
    {
        window.title("Disks");
        getReadyDrives(*l);
        _currDir = "*";
        readOnly(true);
    }
    else
    {
        setDir(path);
        _currDir = getDir();
        window.title(_currDir);
        l->loadFromFile(_currDir);
        if (!showSystemFiles()) for (int i = l->count() - 1; i >= 0; i--) if (isSystem(*l->at(i))) l->remove(i, 1);
        readOnly(false);
    }

    l->history(new History);

    if (path != "*")
    {
        ustring* s = new ustring("..");
        l->insert(0, s);
    }
    tagSet(&_origin, l);

    value(new DataTag(l->clone()));
    sort(cmp);
    lines()->at(0)->readOnly(true);
    selStart(Z_V2I);
    selEnd(Z_V2I);
    scrollTo();
}

void Edit::onMouseRightPressedInternal()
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
            Console* c = new Console(999999, 1000);

            c->readOnly(true);
            c->disableEOLn(true);
            c->disableScroll(true);
            c->readOnly(true);
            c->name("info_console");
            c->visible(true);
            c->style(&transpStyle);
            c->borderStyle(bsNone);
            c->disableSelect(false);
            c->disableResize(true);

            g->alignProp(false);
            g->topWindow(true);
            g->disableMove(false);
            g->disableScroll(false);
            g->disableResize(false);
            g->borderStyle(bsConcave);
            g->tempWindow(true);
            g->disableAlign(true);
            g->style(new Style(RGBAColor(100, 200, 250, 255)));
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
            View* pict = new View(0, 0, 150, (float)(150.0 * id->height() / id->width()));
            pict->style(&transpStyle);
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

void Edit::saveDir(const ustring& path)
{
    ustring dir = readOnly() ? "*" : getDir();
    saveClassToFile<ustring>(path, dir);
}

void Edit::loadDir(const ustring& path)
{
    ustring dir;
    loadClassFromFile<ustring>(dir, path);
    if (dir == "") dir = "e:\\Ready\\";
    loadFromFile(dir);
    window.title(_currDir == "*" ? "Disks" : getDir());
}

void Edit::copyFields(const void* ptr)
{
    Edit* e = (Edit*)ptr;
    tagSet(_origin, e->_origin ? e->_origin->clone() : nullptr);
}

void Edit::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
    View::saveFields(buffer, tab, classes);
    saveClass<ustring>(buffer, tab, "currDir", _currDir, classes);
}

bool Edit::loadFields(JSONData* data, LS2Array* classes)
{
    if (!View::loadFields(data, classes)) return false;
    ustring dir;
    if (!loadClass<ustring>(dir, data, "currDir", classes)) return false;
    loadFromFile(dir);
    return true;
}

void dirsSortP(View* v)
{
    Edit* edit = dynamic_cast<Edit*>(v->context());
    if (edit) edit->sort(compareDirsP);
}

void namesSortP(View* v)
{
    Edit* edit = dynamic_cast<Edit*>(v->context());
    if (edit) edit->sort(compareNamesP);
}

void extSortP(View* v)
{
    Edit* edit = dynamic_cast<Edit*>(v->context());
    if (edit) edit->sort(compareExtP);
}

void dirsSortM(View* v)
{
    Edit* edit = dynamic_cast<Edit*>(v->context());
    if (edit) edit->sort(compareDirsM);
}

void namesSortM(View* v)
{
    Edit* edit = dynamic_cast<Edit*>(v->context());
    if (edit) edit->sort(compareNamesM);
}

void extSortM(View* v)
{
    Edit* edit = dynamic_cast<Edit*>(v->context());
    if (edit) edit->sort(compareExtM);
}

BEGIN(FileList, public VGroup)
public:
    FileList(float w = -1, float h = -1);
    Edit* edit() { return (Edit*)at(1); }
    virtual bool isSaved() { return edit()->isSaved(); }
END(FileList)

FileList::FileList(float w, float h) : VGroup(w, h)
{
    HGroup* bottom = new HGroup(999999, 100);
    bottom->disableCorrectView(true);

    Console* console = new Console;
    console->style(&darkGradStyle);
    console->showGradient(true);
    console->lines()->add(new ustring("Press <Ctrl>+<S> to save changes"));
    console->lines()->add(new ustring("Press <Ctrl>+<F> to search or replace"));
    console->lines()->add(new ustring("Press <F3> to next search"));
    console->lines()->add(new ustring("Press <F4> to next replace"));
    console->lines()->add(new ustring("Press <Ctrl>+<F4> to replace all"));
    console->disableEOLn(true);
    console->name("console");

    Edit* editmain = new Edit(999999, 300);
    editmain->disableResizeT(true);

    GroupFind* gf = new GroupFind;

    editmain->insert(-1, gf);

    bottom->insert(-1, console);

    MenuItem* mi0 = new MenuItem(imSort, "Dir+", dirsSortP, nullptr, editmain);
    MenuItem* mi1 = new MenuItem(imSort, "Names+", namesSortP, nullptr, editmain);
    MenuItem* mi2 = new MenuItem(imSort, "Exts+", extSortP, nullptr, editmain);
    MenuItem* mi3 = new MenuItem(imSort1, "Dir-", dirsSortM, nullptr, editmain);
    MenuItem* mi4 = new MenuItem(imSort1, "Names-", namesSortM, nullptr, editmain);
    MenuItem* mi5 = new MenuItem(imSort1, "Exts-", extSortM, nullptr, editmain);

    mi0->name("MenuItem0");
    mi1->name("MenuItem1");
    mi2->name("MenuItem2");
    mi3->name("MenuItem3");
    mi4->name("MenuItem4");
    mi5->name("MenuItem5");

    HButtonGroup* editmenu = new HButtonGroup();
    editmenu->name("edit menu");

    Separator* sep = new Separator;
    sep->disableHProp(true);
    sep->name("sep");

    editmenu->insert(-1, mi0);
    editmenu->insert(-1, mi1);
    editmenu->insert(-1, mi2);
    editmenu->insert(-1, sep);
    editmenu->insert(-1, mi3);
    editmenu->insert(-1, mi4);
    editmenu->insert(-1, mi5);

    insert(-1, editmenu);
    insert(-1, editmain);
    insert(-1, bottom);
}

#include "Value.cpp"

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

void firstInit()
{
    VButtonGroup* menufile = new VButtonGroup();
    menufile->style(&menuGradStyle);
    menufile->showGradient(true);

    MenuItem* mi1 = new MenuItem(imExit, "Exit program", onExit);

    menufile->insert(-1, mi1);
    menufile->borderStyle(bsConvex);
    menufile->name("menu file");

    HButtonGroup* mainmenu = new HButtonGroup();
    mainmenu->insert(-1, new MenuItem(imFileOpers, "File", nullptr, menufile));
    mainmenu->name("main menu");
    window.main()->insert(-1, mainmenu);
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    firstInit();
    //View* v = new View(RectF(0, 0, 400, 200));
    //v->disableAlign(true);
    //v->showShadow(true);
    //v->name("table");

    //v->multiLine(true);
    //DataTag* dt = new DataTag;
    //for (int i = 0; i < 5; i++)
    //{
    //    DataTag* v = new DataTag;
    //    dt->add(v);
    //    for (int j = 0; j < 5; j++)
    //    {
    //        DataTag* d = new DataTag(50 * i + j);
    //        v->add(d);
    //    }
    //}
    //v->table(true, dt, LineEdit::classIdDef());
    //v->align();

    View* main = window.main();

    FileList* filelist = new FileList;
    filelist->edit()->loadDir(rootPath + "main.json");

    main->insert(-1, filelist);

    DataTag* dlgRes = new DataTag(-1, deInt);
    YesNoCancel* dialog = new YesNoCancel(new Lines({"Changes was not saved.", "Save?"}), dlgRes);
    dialog->visible(false);

    main->insert(-1, dialog);

    main->reCalcRects(false);

    //v->topWindow(true);
    //main->add(v);
    
    //editmain->active(true);

    //View* obj = main;
    //saveClassToFile<View*>(rootPath + "parm.json", obj);
    //View* m = new View;
    //if (!loadClassFromFile<View*>(m, rootPath + "parm.json"))
    //{
    //    int i = 10;
    //    loadClassFromFile<View*>(m, rootPath + "parm.json");
    //}
    //window.main(m);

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

    set_glfw_icon_from_resource(window.window(), mainIcon);

    auto lastFrameTime = std::chrono::steady_clock::now();
    while (!window.shouldClose() && !glfwGetWindowAttrib(window.window(), GLFW_ICONIFIED))
    {
        if (flOnExit)
        {
            if (window.modal())
            {
                int res = (int)*dlgRes;
                if (res == 0)
                {
                    filelist->edit()->rename();
                    break;
                }
                else if (res == 1) break;
                else if (res == 2)
                {
                    dlgRes->setValue(-1, deInt);
                    dialog->visible(false);
                    window.modal(false);
                    flOnExit = false;
                }
            }
            else if (!filelist->isSaved())
            {
                dialog->visible(true);
                dialog->active(true);
                window.modal(true);
            }
            else break;
        }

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

    filelist->edit()->saveDir(rootPath + "main.json");

    return 0;
}
