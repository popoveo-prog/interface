#pragma once

#include "Tools.hpp"

enum DataTagEnh
{
	deNone = 0, deBool = 1, deInt = 2, deDouble = 4, deString = 8, deData = 16, deSet = 32, deTurple = 64,
	deText = 128, deValue = 256, deLinked = 512, deImage = 1024,
	deDefault = deString, deNumber = deDouble | deInt, deArray = deSet | deTurple,
};

class DataTag;
class DataValue
{
protected:
	DataTag* _value = nullptr;

public:
	DataValue() {}
	DataValue(const DataValue& dv);
	virtual ~DataValue() { tagFree(_value); }

	virtual DataTag* value();
	virtual DataTagEnh valueType() const;
	virtual void value(DataTag* tag);
	virtual void valueType(DataTagEnh dt);
	virtual bool hasValue() const { return _value != nullptr; }
	virtual bool hasText() const;
	DataValue* clone();

	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const;
	virtual bool loadFields(JSONData* data, LS2Array* classes);
	virtual void copyFields(const void* ptr);
};

class Value;
#define VALUE_CLASS Array<Value*, true, false, true, true, false, true>
BEGIN(Value, public VALUE_CLASS)
public:
	struct dvStruct { Uint32 a, b; };
	PROPD(Value*, root, nullptr)
protected:
	DataTagEnh _type = deNone;
	union
	{
		void* _pVal = nullptr;
		double _dVal;
		ustring* _sVal;
		Linked* _lVal;
		Value* _vVal;
		Data* _bVal;
		Lines* _tVal;
		dvStruct _structVal;
	};

protected:
	Array<Value*, false, false, true, true, false, true>* _lroot = nullptr;

	virtual void fillPtr(Value** ptr, int count) noexcept override;
	virtual void initPtr(Value* const& ptr) noexcept override;
	virtual void initPtr(Value** ptr, int count) noexcept override;

	// Вспомогательные методы для конверсий
	Value convertFromDouble(DataTagEnh type, bool copyLink = true) const;
	Value convertFromInt(DataTagEnh type, bool copyLink = true) const;
	Value convertFromBool(DataTagEnh type, bool copyLink = true) const;
	Value convertFromString(DataTagEnh type, bool copyLink = true) const;
	Value convertFromData(DataTagEnh type, bool copyLink = true) const;
	Value convertFromSetOrTurple(DataTagEnh type, bool copyLink = true, bool cloneValue = true) const;
	Value convertFromLinkedOrImage(DataTagEnh type, bool copyLink = true) const;
	Value convertFromValue(DataTagEnh type, bool copyLink = true, bool cloneValue = true) const;
	Value convertFromText(DataTagEnh type, bool copyLink = true) const;

	// n-версии (возвращают new Value*)
	Value* nconvertFromDouble(DataTagEnh type, bool copyLink = true) const;
	Value* nconvertFromInt(DataTagEnh type, bool copyLink = true) const;
	Value* nconvertFromBool(DataTagEnh type, bool copyLink = true) const;
	Value* nconvertFromString(DataTagEnh type, bool copyLink = true) const;
	Value* nconvertFromData(DataTagEnh type, bool copyLink = true) const;
	Value* nconvertFromSetOrTurple(DataTagEnh type, bool copyLink = true, bool cloneValue = true) const;
	Value* nconvertFromLinkedOrImage(DataTagEnh type, bool copyLink = true) const;
	Value* nconvertFromValue(DataTagEnh type, bool copyLink = true, bool cloneValue = true) const;
	Value* nconvertFromText(DataTagEnh type, bool copyLink = true) const;

public:
	Array<Value*, false, false, true, true, false, true>* lroot();
	ustring* name() const { return _name; }
	void name(ustring* name) { tagSet(&_name, name ? new ustring(*name) : nullptr); }
	void name(const ustring& name) { tagSet(&_name, new ustring(name)); }
	void name(const char* name) { tagSet(&_name, name ? new ustring(name) : nullptr); }
	void lname(ustring* name) { tagSet(&_name, name); }

	DataTagEnh type() const { return _type; }
	void type(DataTagEnh type) { _type = type; }
	static bool needLink(DataTagEnh type) { return type == deString || type == deData || type == deText || type == deValue || type == deLinked || type == deImage; }

	virtual void clear();
	void clearWithoutName();

	// Основные методы конверсии (возвращают новые объекты)
	Value convertTo(DataTagEnh type, bool copyLink = true, bool cloneValue = true) const;
	Value* nconvertTo(DataTagEnh type, bool copyLink = true, bool cloneValue = true) const;

	// Конкретные методы конверсии (удобный интерфейс)
	Value toString() const;
	Value toDouble() const;
	Value toInt() const;
	Value toBool() const;
	Value toData() const;
	Value toText() const;
	Value toValue(bool copyLink = true) const;
	Value toSet(bool copyLink = true, bool cloneValue = true) const;
	Value toTurple(bool copyLink = true, bool cloneValue = true) const;

	// n-версии (возвращают new Value*)
	Value* ntoString() const;
	Value* ntoDouble() const;
	Value* ntoInt() const;
	Value* ntoBool() const;
	Value* ntoData() const;
	Value* ntoText() const;
	Value* ntoValue(bool copyLink = true) const;
	Value* ntoSet(bool copyLink = true, bool cloneValue = true) const;
	Value* ntoTurple(bool copyLink = true, bool cloneValue = true) const;

	// Старый метод (для обратной совместимости) - изменяет текущий объект
	virtual Value& convert(DataTagEnh type, bool copyLink = true, bool cloneValue = true);

	Value() {}
	Value(const char* c, ustring* name = nullptr);
	Value(double v, DataTagEnh type = deDouble, ustring* name = nullptr);
	Value(Linked* l, DataTagEnh type = deString, ustring* name = nullptr);
	Value(const Value& v, bool copyLink = true, bool cloneValue = true, ustring* name = nullptr);
	virtual ~Value();

	void internalInit(const char* c);
	void internalInit(double v, DataTagEnh type = deDouble);
	void internalInit(Linked* l, DataTagEnh type = deString);
	void internalInit(const Value& v, bool copyLink = true, bool cloneValue = true);

	Value& init();
	Value& init(const char* c);
	Value& init(double v, DataTagEnh type = deDouble);
	Value& init(Linked* l, DataTagEnh type = deString);
	Value& init(const Value& v, bool copyLink = true, bool cloneValue = true);

	virtual Value* clone() const { return new Value(*this); }
	Value value();
	Value* nvalue() { return _type == deValue ? (vVal() ? new Value(*vVal()->lvalue()) : new Value()) : new Value(*this); }
	Value* lvalue() { return _type == deValue ? (vVal() ? vVal()->lvalue() : nullptr) : this; }

	int indexValue(Value* v);

	Value* nget(int i);
	Value get(int i);
	bool nset(int i, Value* v);
	Value* nget(ustring* n);
	bool nset(ustring* n, Value* v);

	inline void*& pVal() { return _pVal; }
	inline ustring*& sVal() { return _sVal; }
	inline Lines*& tVal() { return _tVal; }
	inline Linked*& lVal() { return _lVal; }
	inline Value*& vVal() { return _vVal; }
	inline Data*& bVal() { return _bVal; }
	inline double& dVal() { return _dVal; }
	inline dvStruct& dValStruct() { return _structVal; }

	explicit operator ustring() const { return asString(); }
	explicit operator Data() const { return asData(); }
	explicit operator Lines() const { return asLines(); }
	explicit operator double() const { return asDouble(); }
	explicit operator Uint32() const { return (Uint32)asInt(); }
	explicit operator Int64() const { return asInt(); }
	explicit operator int() const { return (int)asInt(); }
	explicit operator bool() const { return asBool(); }

	bool operator ! () { return !(bool)*this; }
	Value& operator = (const Value& v) { return init(v); }
	Value& operator = (const char* s) { return init(s); }
	Value& operator = (const ustring& s) { return init(new ustring(s), deString); }
	Value& operator = (const Lines& l) { return init(new Lines(l), deText); }
	Value& operator = (double d) { return init(d, deDouble); }
	Value& operator = (const Data& d) { return init(new Data(d), deData); }

	virtual ustring* nasTitle() const;
	virtual ustring asTitle() const;
	Lines* nasTitleLines() const;
	Lines asTitleLines() const;
	virtual ustring* nasString() const;
	virtual ustring asString() const;
	Lines asLines() const;
	Lines* nasLines() const;
	virtual Data* nasData() const;
	virtual Data asData() const;
	virtual double asDouble() const;
	virtual Int64 asInt() const;
	virtual bool asBool() const;

	virtual void saveFieldsInternal(ustring& buffer, int tab, LSArray* classes) const;
	virtual bool loadFieldsInternal(JSONData* data, LS2Array* classes);
	virtual void copyFields(const void* a) override;
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
	virtual bool loadFields(JSONData* data, LS2Array* classes) override;
END(Value)

BEGIN(DataTag, public Value)
protected:
	VPROPCD(int, length, INT_MAX);
	VPROPCD(int, digitsAfterPoint, INT_MAX);
	VPROPCD(bool, normalMode, true);
	VPROPLCD(ImageData*, image, nullptr);
	union
	{
		double _minimum = -DBL_MAX;
		struct { Uint32 a, b; } _min;
	};
	union
	{
		double _maximum = DBL_MAX;
		struct { Uint32 a, b; } _max;
	};
	VPROPCD(int, radix, 10);
	ustring* _vTrue = nullptr;
	ustring* _vFalse = nullptr;
	Lines* _lines = nullptr;

public:
	void root(DataTag* root) { _root = root; }
	DataTag* root() { return (DataTag*)_root; }
	virtual void changed() { update(); }
	ustring* vTrue() const { return _vTrue ? _vTrue : &sTrue; }
	ustring* vFalse() const { return _vFalse ? _vFalse : &sFalse; }
	void vTrue(ustring* vTrue) { tagSet(&_vTrue, vTrue); changed(); }
	void vFalse(ustring* vFalse) { tagSet(&_vFalse, vFalse); changed(); }
	double minimum() const { return _minimum; }
	double maximum() const { return _maximum; }
	void minimum(double minimum) { _minimum = minimum; changed(); }
	void maximum(double maximum) { _maximum = maximum; changed(); }

	void valueClear() { Value::clearWithoutName(); }
	void thisClear();
	void thisInit(const DataTag& vv);

	virtual ustring* nasTitle() const override;
	virtual ustring asTitle() const override;

	void internalInit();
	void internalInit(const DataTag& v, bool copyLink = true, bool cloneValue = true);
	void internalInit(const char* s);
	void internalInit(Linked* l, DataTagEnh type = deText);
	void internalInit(double v, DataTagEnh type = deDouble);

	virtual void clear() override;
	void clearWithoutName();

	DataTag& init();
	DataTag& init(const DataTag& v, bool copyLink = true, bool cloneValue = true);
	DataTag& init(const char* c);
	DataTag& init(double v, DataTagEnh type = deDouble);
	DataTag& init(Linked* l, DataTagEnh type = deText);

	DataTag& setValue();
	DataTag& setValue(const Value& v, bool copyLink = true, bool cloneValue = true);
	DataTag& setValue(const char* c);
	DataTag& setValue(double v, DataTagEnh type = deDouble);
	DataTag& setValue(Linked* l, DataTagEnh type = deText);

	DataTag() : Value() {}
	DataTag(double v, DataTagEnh type = deDouble, ustring* name = nullptr) : Value(v, type, name) { update(); }
	DataTag(Linked* l, DataTagEnh type = deText, ustring* name = nullptr) : Value(l, type, name) { update(); }
	DataTag(const char* s, ustring* name = nullptr) : Value(s, name) { update(); }
	DataTag(const Value& v, bool copyLink = true, bool cloneValue = true, ustring* name = nullptr) : Value(v, copyLink, cloneValue, name) { update(); }
	DataTag(const DataTag& d, const Value& v, bool copyLink = true, bool cloneValue = true, ustring* name = nullptr) : Value(v, copyLink, cloneValue, name) { thisInit(d); };

	virtual ~DataTag();

	virtual Lines* lines();
	virtual void lines(Lines* l, bool saveHistory = false, Vector2I se = Z_V2I, Vector2I ss = Z_V2I, bool square = false, bool insertMode = true);

	// Методы конверсии (скрывают методы Value)
	DataTag convertTo(DataTagEnh type, bool copyLink = true, bool cloneValue = true) const;
	DataTag* nconvertTo(DataTagEnh type, bool copyLink = true, bool cloneValue = true) const;

	// Конкретные методы конверсии (скрывают методы Value)
	DataTag toString() const;
	DataTag toDouble() const;
	DataTag toInt() const;
	DataTag toBool() const;
	DataTag toData() const;
	DataTag toText() const;
	DataTag toValue(bool copyLink = true) const;
	DataTag toSet(bool copyLink = true, bool cloneValue = true) const;
	DataTag toTurple(bool copyLink = true, bool cloneValue = true) const;

	// n-версии (скрывают методы Value)
	DataTag* ntoString() const;
	DataTag* ntoDouble() const;
	DataTag* ntoInt() const;
	DataTag* ntoBool() const;
	DataTag* ntoData() const;
	DataTag* ntoText() const;
	DataTag* ntoValue(bool copyLink = true) const;
	DataTag* ntoSet(bool copyLink = true, bool cloneValue = true) const;
	DataTag* ntoTurple(bool copyLink = true, bool cloneValue = true) const;

	virtual Value& convert(DataTagEnh type, bool copyLink = true, bool cloneValue = true) override;
	virtual DataTag* clone() const override { return new DataTag(*this); }
	virtual void validate();
	virtual void update();

	DataTag& operator = (const DataTag& v) { return setValue(v); }
	DataTag& operator = (const char* s) { return setValue(s); }
	DataTag& operator = (const ustring& s) { return setValue(new ustring(s), deString); }
	DataTag& operator = (const Lines& l) { return setValue(new Lines(l), deText); }
	DataTag& operator = (double d) { return setValue(d, deDouble); }
	DataTag& operator = (const Data& d) { return setValue(new Data(d), deData); }

	virtual void copyFields(const void* a) override;
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
	virtual bool loadFields(JSONData* data, LS2Array* classes) override;

	DataTag* at(int idx) { return (DataTag*)(((Value*)this)->at(idx)); }
	DataTag* at(int idx, DataTag* dt) { ((Value*)this)->at(idx, dt); }
END(DataTag)

double round(double value, int decimalPlaces, bool makeRound);
NumRetVal scanNumber(ustring* text);
NumRetVal scanNumber(Lines* text);
ustring numberFormat(double value, int radix = 10, bool normalMode = false, int afterCount = INT_MAX, double min = -DBL_MAX, double max = DBL_MAX);
