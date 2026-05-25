#ifndef CLIP_H_INCLUDED
#define CLIP_H_INCLUDED

#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>

namespace clip {

    // ==================== ТЕКСТ ====================
    bool set_text(const std::string& text) {
        if (!OpenClipboard(nullptr)) return false;

        EmptyClipboard();

        // 1. Узнаем размер, необходимый для конвертации из UTF-8 в UTF-16
        int wsize = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, NULL, 0);
        if (wsize == 0) {
            CloseClipboard();
            return false;
        }

        // 2. Выделяем память в куче Windows (GlobalAlloc) 
        // Размер в байтах: количество символов * sizeof(wchar_t)
        HGLOBAL hGlobal = GlobalAlloc(GMEM_MOVEABLE, wsize * sizeof(wchar_t));
        if (!hGlobal) {
            CloseClipboard();
            return false;
        }

        // 3. Блокируем память и производим конвертацию
        wchar_t* pGlobal = static_cast<wchar_t*>(GlobalLock(hGlobal));
        if (!pGlobal) {
            GlobalFree(hGlobal);
            CloseClipboard();
            return false;
        }

        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, pGlobal, wsize);
        GlobalUnlock(hGlobal);

        // 4. Устанавливаем данные как CF_UNICODETEXT
        if (!SetClipboardData(CF_UNICODETEXT, hGlobal)) {
            GlobalFree(hGlobal);
            CloseClipboard();
            return false;
        }

        // После SetClipboardData система сама управляет памятью hGlobal, 
        // GlobalFree вызывать НЕ НУЖНО (в случае успеха).
        CloseClipboard();
        return true;
    }

    bool get_text(std::string& text) {
        if (!OpenClipboard(nullptr)) return false;

        // 1. Используем CF_UNICODETEXT вместо CF_TEXT
        HANDLE hData = GetClipboardData(CF_UNICODETEXT);
        if (!hData) {
            CloseClipboard();
            return false;
        }

        // 2. Работаем с wchar_t* (UTF-16)
        wchar_t* pText = static_cast<wchar_t*>(GlobalLock(hData));
        if (pText) {
            // 3. Конвертируем UTF-16 (wstring) в UTF-8 (std::string)
            // Чтобы расширенные символы корректно хранились в std::string
            int size_needed = WideCharToMultiByte(CP_UTF8, 0, pText, -1, NULL, 0, NULL, NULL);
            std::vector<char> buffer(size_needed);
            WideCharToMultiByte(CP_UTF8, 0, pText, -1, buffer.data(), size_needed, NULL, NULL);

            text.assign(buffer.data());
        }
        else {
            text = "";
        }

        GlobalUnlock(hData);
        CloseClipboard();

        return true;
    }

    // ==================== ИЗОБРАЖЕНИЯ ====================
    class image {
    public:
        image() : data_(nullptr), width_(0), height_(0), channels_(4) {}

        // Создание из данных stb_image (RGB или RGBA)
        image(const uint8_t* pixel_data, int width, int height, int channels = 4)
            : width_(width), height_(height), channels_(channels) {
            int actual_channels = (channels == 3 || channels == 4) ? channels : 4;
            channels_ = actual_channels;

            size_t size = width * height * channels_;
            data_ = new uint8_t[size];
            if (pixel_data) {
                memcpy(data_, pixel_data, size);
            }
            else {
                memset(data_, 0, size);
            }
        }

        ~image() { delete[] data_; }

        // Копирование
        image(const image& other)
            : width_(other.width_), height_(other.height_), channels_(other.channels_) {
            size_t size = width_ * height_ * channels_;
            data_ = new uint8_t[size];
            memcpy(data_, other.data_, size);
        }

        image& operator=(const image& other) {
            if (this != &other) {
                delete[] data_;
                width_ = other.width_;
                height_ = other.height_;
                channels_ = other.channels_;

                size_t size = width_ * height_ * channels_;
                data_ = new uint8_t[size];
                memcpy(data_, other.data_, size);
            }
            return *this;
        }

        // Доступ к данным
        const uint8_t* data() const { return data_; }
        uint8_t* data() { return data_; }

        int width() const { return width_; }
        int height() const { return height_; }
        int channels() const { return channels_; } // 3 = RGB, 4 = RGBA

        // Конвертация RGB -> RGBA (добавить альфа-канал)
        void add_alpha_channel(uint8_t alpha = 255) {
            if (channels_ != 3) return;

            size_t new_size = width_ * height_ * 4;
            uint8_t* new_data = new uint8_t[new_size];

            for (int i = 0; i < width_ * height_; i++) {
                new_data[i * 4 + 0] = data_[i * 3 + 0]; // R
                new_data[i * 4 + 1] = data_[i * 3 + 1]; // G
                new_data[i * 4 + 2] = data_[i * 3 + 2]; // B
                new_data[i * 4 + 3] = alpha;          // A
            }

            delete[] data_;
            data_ = new_data;
            channels_ = 4;
        }

    private:
        uint8_t* data_;
        int width_;
        int height_;
        int channels_;
    };

    bool set_image(const image& img) {
        if (!OpenClipboard(nullptr)) return false;

        EmptyClipboard();

        int width = img.width();
        int height = img.height();
        int channels = img.channels();

        // Подготовить данные: всегда 32-bit BGRA для Windows
        std::vector<uint8_t> bgra_data(width * height * 4);

        if (channels == 4) {
            // RGBA -> BGRA
            const uint8_t* rgba = img.data();
            for (int i = 0; i < width * height; i++) {
                bgra_data[i * 4 + 0] = rgba[i * 4 + 2]; // B
                bgra_data[i * 4 + 1] = rgba[i * 4 + 1]; // G
                bgra_data[i * 4 + 2] = rgba[i * 4 + 0]; // R
                bgra_data[i * 4 + 3] = rgba[i * 4 + 3]; // A
            }
        }
        else if (channels == 3) {
            // RGB -> BGRA (добавить альфа)
            const uint8_t* rgb = img.data();
            for (int i = 0; i < width * height; i++) {
                bgra_data[i * 4 + 0] = rgb[i * 3 + 2]; // B
                bgra_data[i * 4 + 1] = rgb[i * 3 + 1]; // G
                bgra_data[i * 4 + 2] = rgb[i * 3 + 0]; // R
                bgra_data[i * 4 + 3] = 255;          // A
            }
        }
        else {
            CloseClipboard();
            return false;
        }

        // Создать DIB заголовок
        BITMAPINFOHEADER bih;
        ZeroMemory(&bih, sizeof(bih));
        bih.biSize = sizeof(BITMAPINFOHEADER);
        bih.biWidth = width;
        bih.biHeight = -height; // top-down
        bih.biPlanes = 1;
        bih.biBitCount = 32;
        bih.biCompression = BI_RGB;
        bih.biSizeImage = width * height * 4;

        // Выделить память для DIB
        DWORD dib_size = sizeof(BITMAPINFOHEADER) + bih.biSizeImage;
        HGLOBAL hDib = GlobalAlloc(GMEM_MOVEABLE, dib_size);
        if (!hDib) {
            CloseClipboard();
            return false;
        }

        // Скопировать данные
        uint8_t* pDib = static_cast<uint8_t*>(GlobalLock(hDib));
        if (!pDib) {
            CloseClipboard();
            return false;
        }

        memcpy(pDib, &bih, sizeof(bih));
        memcpy(pDib + sizeof(bih), bgra_data.data(), bih.biSizeImage);
        GlobalUnlock(hDib);

        // Поместить в буфер
        SetClipboardData(CF_DIB, hDib);
        CloseClipboard();
        GlobalFree(hDib);

        return true;
    }

    bool get_image(image& img) {
        if (!OpenClipboard(nullptr)) return false;

        HANDLE hData = GetClipboardData(CF_DIB);
        if (!hData) {
            CloseClipboard();
            return false;
        }

        uint8_t* pData = static_cast<uint8_t*>(GlobalLock(hData));
        if (!pData) {
            CloseClipboard();
            return false;
        }
        BITMAPINFOHEADER* bih = reinterpret_cast<BITMAPINFOHEADER*>(pData);

        // Проверить формат (только 32-bit пока)
        if (bih->biBitCount != 32 || bih->biCompression != BI_RGB) {
            GlobalUnlock(hData);
            CloseClipboard();
            return false;
        }

        int width = bih->biWidth;
        int height = abs(bih->biHeight);
        bool top_down = bih->biHeight < 0;

        // Получить данные изображения
        uint8_t* image_data = pData + bih->biSize;

        // BGRA -> RGBA
        std::vector<uint8_t> rgba_data(width * height * 4);

        for (int y = 0; y < height; y++) {
            int src_y = top_down ? y : (height - 1 - y);
            const uint8_t* src_row = image_data + src_y * width * 4;
            uint8_t* dst_row = rgba_data.data() + y * width * 4;

            for (int x = 0; x < width; x++) {
                dst_row[x * 4 + 0] = src_row[x * 4 + 2]; // R
                dst_row[x * 4 + 1] = src_row[x * 4 + 1]; // G
                dst_row[x * 4 + 2] = src_row[x * 4 + 0]; // B
                dst_row[x * 4 + 3] = src_row[x * 4 + 3]; // A
            }
        }

        GlobalUnlock(hData);
        CloseClipboard();

        img = image(rgba_data.data(), width, height, 4);
        return true;
    }

}

#endif CLIP_H_INCLUDED
