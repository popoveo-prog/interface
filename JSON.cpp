#ifndef JSON_cpp
#define JSON_cpp

#include <cmath>
#include <cctype>
#include <cstring>

enum JSONType
{
    tNull,
    tString,
    tBool,
    tDouble,
    tStruc,
    tArray
};

class JSONData;
struct JSONValue 
{
    union 
    {
        ustring* str;
        double number;
        JSONData* struc;
        JSONValue* array;  // Массив значений любого типа
        bool boolean;
    };
    JSONType type;         // Тип хранимого значения
    int count;             // Для массивов - количество элементов
};

struct JSONField 
{
    ustring* name;
    JSONValue value;
    // type и count теперь внутри JSONValue
};

class JSONData : public Linked
{
public:
    JSONField* fields;
    int fieldCount;
    int errorLine;      // Строка ошибки
    int errorColumn;    // Колонка ошибки
    ustring* errorMsg;  // Сообщение об ошибке
    
    JSONData() : fields(nullptr), fieldCount(0), errorLine(-1), errorColumn(-1), errorMsg(nullptr) {}
    virtual ~JSONData();

    JSONField* at(int index) { return (*this)[index]; }
    JSONField* at(const char* name) { return (*this)[name]; }
    JSONField* operator[] (int index) { return index >= 0 && index < fieldCount ? fields + index : nullptr; }
    JSONField* operator[] (const char* name) 
    { 
        for (int i = 0; i < fieldCount; i++) if (*fields[i].name == name) return fields + i;
        return nullptr;
    }
};

// Вспомогательные функции для очистки памяти
void cleanupValue(JSONValue& value);

JSONData::~JSONData() 
{
    if (fields) 
    {
        for (int i = 0; i < fieldCount; i++) 
        {
            tagFree(fields[i].name);
            cleanupValue(fields[i].value);
        }
        delete[] fields;
    }
    delete errorMsg;
}

void cleanupValue(JSONValue& value) 
{
    switch (value.type) 
    {
        case tString:
            tagFree(value.str);
            break;
        case tStruc:
            delete value.struc;
            break;
        case tArray:
            if (value.array && value.count > 0) 
            {
                for (int i = 0; i < value.count; i++) cleanupValue(value.array[i]);
                delete[] value.array;
            }
            break;
        case tDouble:
        case tBool:
        case tNull:
            // Для простых типов ничего не делаем
            break;
    }
}

class JSONParser : public Linked
{
private:
    const ustring* text_;
    const Uint32* data_;
    int length_;
    int pos_;
    int line_;
    int column_;

public:
    JSONParser() : data_(nullptr), length_(0), pos_(0), line_(1), column_(1), text_(nullptr) {}
    JSONParser(const ustring* text) : data_(text->data()), length_(text->count()), pos_(0), line_(1), column_(1), text_(text) { tagLink(text_); }
    JSONParser(const JSONParser& parser) : data_(parser.data_), length_(parser.length_), pos_(parser.pos_), line_(parser.line_), column_(parser.column_), text_(parser.text_) { tagLink(text_); }
    virtual ~JSONParser() { tagFree(text_); }

    JSONData* parse() 
    {
        skipWhitespace();
        if (pos_ >= length_) return createError("Unexpected end of input", line_, column_);
        
        if (data_[pos_] == '{') return parseObject();
        else if (data_[pos_] == '[') 
        {
            // Обработка корневого массива - создаем объект-обертку
            JSONValue arrayValue;
            memset(&arrayValue, 0, sizeof(JSONValue));
            
            if (!parseArray(arrayValue)) 
            {
                cleanupValue(arrayValue);
                return createError("Failed to parse array", line_, column_);
            }
            
            JSONData* result = new JSONData();
            result->fields = new JSONField[1];
            result->fieldCount = 1;
            result->fields[0].name = new ustring("root");
            result->fields[0].value = arrayValue;
            return result;
        }
        return createError("Expected '{' or '['", line_, column_);
    }

private:
    void updatePosition(Uint32 ch) 
    {
        if (ch == '\n') 
        {
            line_++;
            column_ = 1;
        } 
        else column_++;
    }

    void skipWhitespace() 
    {
        while (pos_ < length_ && 
               (data_[pos_] == ' ' || data_[pos_] == '\t' || 
                data_[pos_] == '\n' || data_[pos_] == '\r')) 
        {
            updatePosition(data_[pos_]);
            pos_++;
        }
    }

    Uint32 currentChar() const 
    {
        if (pos_ >= length_) return 0;
        return data_[pos_];
    }

    Uint32 nextChar() 
    {
        if (pos_ < length_) 
        {
            updatePosition(data_[pos_]);
            pos_++;
        }
        return currentChar();
    }

    bool expectChar(Uint32 expected) 
    {
        skipWhitespace();
        if (currentChar() == expected) 
        {
            updatePosition(data_[pos_]);
            pos_++;
            return true;
        }
        return false;
    }

    JSONData* createError(const char* message, int line, int column) 
    {
        JSONData* result = new JSONData();
        result->fields = nullptr;
        result->fieldCount = 0;
        result->errorLine = line;
        result->errorColumn = column;
        result->errorMsg = new ustring(message);
        return result;
    }

    JSONData* parseObject() 
    {
        int startLine = line_;
        int startColumn = column_;
        
        if (!expectChar('{')) return createError("Expected '{'", line_, column_);
        
        JSONData* result = new JSONData();
        JSONField* fields = nullptr;
        int fieldCount = 0;
        int capacity = 0;
        
        skipWhitespace();
        
        // Обработка пустого объекта
        if (currentChar() == '}') 
        {
            updatePosition(data_[pos_]);
            pos_++;
            result->fields = nullptr;
            result->fieldCount = 0;
            return result;
        }
        
        while (currentChar() != '}' && pos_ < length_) 
        {
            // Парсим имя поля
            ustring* fieldName = parseString();
            if (!fieldName) 
            {
                cleanupObjectResources(fields, fieldCount);
                delete result;
                return createError("Expected string field name", line_, column_);
            }
            
            if (!expectChar(':')) 
            {
                tagFree(fieldName);
                cleanupObjectResources(fields, fieldCount);
                delete result;
                return createError("Expected ':' after field name", line_, column_);
            }
            
            // Парсим значение
            JSONValue value;
            memset(&value, 0, sizeof(JSONValue));
            if (!parseValue(value)) 
            {
                tagFree(fieldName);
                cleanupObjectResources(fields, fieldCount);
                delete result;
                return createError("Failed to parse value", line_, column_);
            }
            
            // Увеличиваем массив при необходимости
            if (fieldCount >= capacity) 
            {
                int newCapacity = capacity == 0 ? 4 : capacity * 2;
                JSONField* newFields = new JSONField[newCapacity];
                for (int i = 0; i < fieldCount; i++) newFields[i] = fields[i];
                delete[] fields;
                fields = newFields;
                capacity = newCapacity;
            }
            
            fields[fieldCount].name = fieldName;
            tagLink(fieldName);
            fields[fieldCount].value = value;
            fieldCount++;
            
            skipWhitespace();
            if (currentChar() == ',') 
            {
                updatePosition(data_[pos_]);
                pos_++;
                skipWhitespace();
            } 
            else if (currentChar() != '}') 
            {
                // Ошибка: ожидается запятая или закрывающая скобка
                cleanupObjectResources(fields, fieldCount);
                delete result;
                return createError("Expected ',' or '}'", line_, column_);
            }
        }
        
        if (!expectChar('}')) 
        {
            cleanupObjectResources(fields, fieldCount);
            delete result;
            return createError("Expected '}'", line_, column_);
        }
        
        result->fields = fields;
        result->fieldCount = fieldCount;
        return result;
    }

    void cleanupObjectResources(JSONField* fields, int fieldCount) 
    {
        if (!fields) return;
        
        for (int i = 0; i < fieldCount; i++) 
        {
            tagFree(fields[i].name);
            cleanupValue(fields[i].value);
        }
        delete[] fields;
    }

    bool parseValue(JSONValue& value) 
    {
        memset(&value, 0, sizeof(JSONValue));
        skipWhitespace();
        Uint32 ch = currentChar();
        
        if (ch == '"') 
        {
            // Строка
            ustring* str = parseString();
            if (!str) return false;
            value.str = str;
            tagLink(str);
            value.type = tString;
            value.count = 0;
            return true;
        } 
        else if (ch == '{') 
        {
            // Объект
            JSONData* obj = parseObject();
            if (!obj) return false;
            value.struc = obj;
            value.type = tStruc;
            value.count = 0;
            return true;
        } 
        else if (ch == '[') 
        {
            // Массив
            return parseArray(value);
        } 
        else if ((ch >= '0' && ch <= '9') || ch == '-') 
        {
            // Число (знак '+' убран - невалиден в JSON)
            return parseNumber(value);
        } 
        else if (ch == 't' || ch == 'f' || ch == 'n') 
        {
            // true, false, null
            return parseLiteral(value);
        }
        
        return false;
    }

    bool parseArray(JSONValue& value) 
    {
        memset(&value, 0, sizeof(JSONValue));
        value.type = tArray;
        value.count = 0;
        value.array = nullptr;
        
        if (!expectChar('[')) return false;
        
        JSONValue* items = nullptr;
        int itemCount = 0;
        int capacity = 0;
        
        skipWhitespace();
        
        // Проверяем пустой массив
        if (currentChar() == ']') 
        {
            updatePosition(data_[pos_]);
            pos_++;
            return true;
        }
        
        while (currentChar() != ']' && pos_ < length_) 
        {
            JSONValue itemValue;
            memset(&itemValue, 0, sizeof(JSONValue));
            
            if (!parseValue(itemValue)) 
            {
                // Очистка уже распарсенных элементов
                cleanupArray(items, itemCount);
                return false;
            }
        
            // Увеличиваем массив при необходимости
            if (itemCount >= capacity) 
            {
                int newCapacity = capacity == 0 ? 4 : capacity * 2;
                JSONValue* newItems = new JSONValue[newCapacity];
                for (int i = 0; i < itemCount; i++) newItems[i] = items[i];
                delete[] items;
                items = newItems;
                capacity = newCapacity;
            }
            
            items[itemCount] = itemValue;
            itemCount++;
            
            skipWhitespace();
            if (currentChar() == ',') 
            {
                updatePosition(data_[pos_]);
                pos_++;
                skipWhitespace();
            } 
            else if (currentChar() != ']') 
            {
                cleanupArray(items, itemCount);
                return false;
            }
        }
        
        if (!expectChar(']')) 
        {
            cleanupArray(items, itemCount);
            return false;
        }
        
        value.array = items;
        value.count = itemCount;
        return true;
    }

    bool parseNumber(JSONValue& value) 
    {
        int start = pos_;
        bool hasDecimal = false;
        bool hasExponent = false;
        bool hasSign = false;
        
        // Обрабатываем знак (только минус, плюс невалиден)
        if (currentChar() == '-') 
        {
            hasSign = true;
            updatePosition(data_[pos_]);
            pos_++;
            if (pos_ >= length_) return false;
        }
        
        // Проверяем ведущие нули
        if (currentChar() == '0') 
        {
            updatePosition(data_[pos_]);
            pos_++;
            // После нуля может быть только точка, экспонента или конец числа
            if (pos_ < length_ && data_[pos_] >= '0' && data_[pos_] <= '9') return false; // Ведущий ноль не допускается
        } 
        else if (currentChar() >= '1' && currentChar() <= '9') 
        {
            // Парсим целую часть
            while (pos_ < length_ && data_[pos_] >= '0' && data_[pos_] <= '9') 
            {
                updatePosition(data_[pos_]);
                pos_++;
            }
        } 
        else return false; // Должна быть цифра
        
        // Десятичная часть
        if (currentChar() == '.') 
        {
            hasDecimal = true;
            updatePosition(data_[pos_]);
            pos_++;
            // После точки должна быть хотя бы одна цифра
            if (pos_ >= length_ || data_[pos_] < '0' || data_[pos_] > '9') return false;
            while (pos_ < length_ && data_[pos_] >= '0' && data_[pos_] <= '9') 
            {
                updatePosition(data_[pos_]);
                pos_++;
            }
        }
        
        // Экспонента
        if (currentChar() == 'e' || currentChar() == 'E') 
        {
            hasExponent = true;
            updatePosition(data_[pos_]);
            pos_++;
            if (pos_ >= length_) return false;
            
            if (currentChar() == '-' || currentChar() == '+') 
            {
                updatePosition(data_[pos_]);
                pos_++;
                if (pos_ >= length_) return false;
            }
            
            // После e/E и знака должна быть хотя бы одна цифра
            if (data_[pos_] < '0' || data_[pos_] > '9') return false;
            
            while (pos_ < length_ && data_[pos_] >= '0' && data_[pos_] <= '9') 
            {
                updatePosition(data_[pos_]);
                pos_++;
            }
        }
        
        // Преобразуем в число
        ustring* numStr = new ustring((Uint32*)data_ + start, pos_ - start);
        double number = convertStringToDouble(numStr);
        if (std::isnan(number)) return false;
        
        value.number = number;
        value.type = tDouble;
        value.count = 0;
        return true;
    }

    bool parseLiteral(JSONValue& value) 
    {
        memset(&value, 0, sizeof(JSONValue));
        
        if (compareLiteral("true", 4)) 
        {
            value.boolean = true;
            value.type = tBool;
            value.count = 0;
            return true;
        } 
        else if (compareLiteral("false", 5)) 
        {
            value.boolean = false;
            value.type = tBool;
            value.count = 0;
            return true;
        } 
        else if (compareLiteral("null", 4)) 
        {
            value.type = tNull;
            value.count = 0;
            return true;
        }
        return false;
    }

    bool compareLiteral(const char* literal, int len) 
    {
        if (!literal || len <= 0) return false;
        if (pos_ + len > length_) return false;
        
        for (int i = 0; i < len && pos_ + i < length_; i++) 
        {
            if (data_[pos_ + i] != (Uint32)literal[i]) return false;
        }
        
        for (int i = 0; i < len; i++) 
        {
            updatePosition(data_[pos_]);
            pos_++;
        }
        return true;
    }

    ustring* parseString() 
    {
        if (!expectChar('"')) return nullptr;
        
        ustring* result = new ustring();
        bool escaped = false;
        
        while (pos_ < length_) 
        {
            Uint32 ch = currentChar();
            
            if (escaped) 
            {
                escaped = false;
                if (!parseEscapeSequence(result)) 
                {
                    tagFree(result);
                    return nullptr;
                }
                // parseEscapeSequence уже двигает pos_
            } 
            else 
            {
                if (ch == '"') 
                {
                    updatePosition(data_[pos_]);
                    pos_++;
                    return result;
                } 
                else if (ch == '\\') 
                {
                    escaped = true;
                    updatePosition(data_[pos_]);
                    pos_++;
                } 
                else if (ch >= 0x20 && ch != 0x7F) 
                { // допустимые символы (исключая DEL)
                    result->add(ch);
                    updatePosition(data_[pos_]);
                    pos_++;
                } 
                else 
                {
                    tagFree(result);
                    return nullptr;
                }
            }
        }
        
        tagFree(result);
        return nullptr;
    }

    bool parseEscapeSequence(ustring* result) 
    {
        if (pos_ >= length_) return false;
        
        Uint32 ch = currentChar();
        updatePosition(data_[pos_]);
        pos_++; // пропускаем escape-символ
        
        switch (ch) 
        {
            case '"': result->add('"'); break;
            case '\\': result->add('\\'); break;
            case '/': result->add('/'); break;
            case 'b': result->add('\b'); break;
            case 'f': result->add('\f'); break;
            case 'n': result->add('\n'); break;
            case 'r': result->add('\r'); break;
            case 't': result->add('\t'); break;
            case 'u': 
                return parseUnicodeEscape(result);
            default:
                // Невалидная escape-последовательность
                return false;
        }
        return true;
    }

    bool parseUnicodeEscape(ustring* result) 
    {
        int savedPos = pos_;
        
        // Проверяем ДО чтения
        if (pos_ + 4 > length_) return false;
        
        // Читаем первый код
        Uint32 firstCode = parseHexDigits(4);
        if (firstCode == (Uint32)-1) 
        {
            pos_ = savedPos;
            return false;
        }
        
        // Проверяем, является ли это высоким суррогатом
        if (firstCode >= 0xD800 && firstCode <= 0xDBFF) 
        {
            // Это высокий суррогат - ожидаем низкий суррогат
            if (savedPos + 10 <= length_ && data_[savedPos + 4] == '\\' && data_[savedPos + 5] == 'u') 
            {
                pos_ = savedPos + 6; // Пропускаем \u
                Uint32 secondCode = parseHexDigits(4);
                if (secondCode >= 0xDC00 && secondCode <= 0xDFFF) 
                {
                    // Собираем полную кодовую точку
                    Uint32 codePoint = 0x10000 + ((firstCode - 0xD800) << 10) + 
                                      (secondCode - 0xDC00);
                    result->add(codePoint);
                    return true;
                }
                // Неверный низкий суррогат
                pos_ = savedPos;
                return false;
            }
            // Неполная суррогатная пара
            pos_ = savedPos;
            return false;
        }
        else 
        {
            // Обычная кодовая точка (не суррогат)
            result->add(firstCode);
            return true;
        }
    }
    
    Uint32 parseHexDigits(int count) 
    {
        Uint32 result = 0;
        for (int i = 0; i < count; i++) 
        {
            if (pos_ >= length_) return (Uint32)-1;
            
            Uint32 ch = currentChar();
            Uint32 digit = 0;
            
            if (ch >= '0' && ch <= '9') digit = ch - '0';
            else if (ch >= 'a' && ch <= 'f') digit = ch - 'a' + 10;
            else if (ch >= 'A' && ch <= 'F') digit = ch - 'A' + 10;
            else return (Uint32)-1;
            
            result = (result << 4) | digit;
            updatePosition(data_[pos_]);
            pos_++;
        }
        return result;
    }
    
    void cleanupArray(JSONValue* array, int count) 
    {
        if (!array) return;
        for (int i = 0; i < count; i++) cleanupValue(array[i]);
        delete[] array;
    }

    double convertStringToDouble(const ustring* str) 
    {
        NumRetVal res = scanNumber((ustring*)str);
        if (!res) return std::nan("");
        return (double)res;
    }
};

struct JSONResult
{
protected:
    JSONParser* _parser;
    JSONData* _data;
public:
    JSONResult()
    {
        _parser = nullptr;
        _data = nullptr;
    }
    JSONResult(const JSONResult& res)
    {
        _parser = res._parser;
        _data = res._data;
        tagLink(_parser);
        tagLink(_data);
    }
    virtual ~JSONResult()
    {
        tagFree(_parser);
        tagFree(_data);
    }
public:
    JSONParser* parser() { return _parser; }
    JSONData* data() { return _data; }
    void parser(JSONParser* parser) { tagSet(&_parser, parser); }
    void data(JSONData* data) { tagSet(&_data, data); }
};

// Основные функции
JSONResult parseJSON(const ustring* text)
{
    JSONResult res;
    res.parser(new JSONParser(text));
    res.data(res.parser()->parse());
    return res;
}

JSONResult parseJSON(const JSONParser& parser)
{
    JSONResult res;
    res.parser(new JSONParser(parser));
    res.data(res.parser()->parse());
    return res;
}

#endif
