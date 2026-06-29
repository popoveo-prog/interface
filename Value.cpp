#pragma once

DataValue::DataValue(const DataValue& dv)
{
	_value = &dv && dv._value ? dv._value->clone() : nullptr;
	tagLink(_value);
}

DataTag* DataValue::value()
{
	return _value ? _value : _value = new DataTag;
}

DataTagEnh DataValue::valueType() const
{
	return _value ? _value->type() : deNone;
}

void DataValue::value(DataTag* tag)
{
	if (!tag) return;
	tagSet(&_value, tag);
}

void DataValue::valueType(DataTagEnh dt)
{
	if (!_value) tagSet(&_value, new DataTag);
	_value->convert(dt);
}

bool DataValue::hasText() const
{
	if (!_value) return false;
	Lines* l = _value->_lines;
	if (!l) return false;
	int lc = l->count();
	if (!lc) return false;
	if (lc > 1) return true;
	return l->at(0)->count() != 0;
}

DataValue* DataValue::clone() { return new DataValue(*this); }

void DataValue::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	saveClass<DataTag*>(buffer, tab, "value", _value, classes);
}

bool DataValue::loadFields(JSONData* data, LS2Array* classes)
{
	DataTag* v;
	if (!loadClass<DataTag*>(v, data, "value", classes)) return false;
	tagSet(&_value, v);
	return true;
}

void DataValue::copyFields(const void* ptr)
{
	DataValue* v = (DataValue*)ptr;
	tagSet(&_value, v->_value ? v->_value->clone() : nullptr);
}

//-------------------------------------------------------------------------------------------------------

void Value::fillPtr(Value** ptr, int count) noexcept
{
	for (int i = 0; i < count; i++)
	{
		Value* v = new Value;
		tagLink(v);
		ptr[i] = v;
	}
}

Array<Value*, false, false, true, true, false, true>* Value::lroot()
{
	if (_lroot) return _lroot;
	_lroot = new Array<Value*, false, false, true, true, false, true>();
	tagLink(_lroot);
	return _lroot;
}

void Value::clear()
{
	VALUE_CLASS::clear();
	if (needLink(_type)) tagFree(pVal());
	_pVal = nullptr;
	tagSet(&_name, nullptr);
	_type = deNone;
}

void Value::clearWithoutName()
{
	VALUE_CLASS::clear();
	if (needLink(_type)) tagFree(pVal());
	_pVal = nullptr;
	_type = deNone;
}

//-------------------------------------------------------------------------------------------------------
// Вспомогательные методы для конверсий (возвращают Value)
//-------------------------------------------------------------------------------------------------------

Value Value::convertFromDouble(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deInt:
		return Value(static_cast<double>((Int64)(((Value*)this)->dVal())), deInt);
	case deString:
		return Value(new ustring(numberFormat(((Value*)this)->dVal(), 10, true)), deString);
	case deBool:
		return Value(((Value*)this)->dVal() == 0 ? 0.0 : 1.0, deBool);
	case deSet:
	case deTurple:
	{
		Value result(nullptr, type);
		result.add(new Value(((Value*)this)->dVal(), deDouble));
		return result;
	}
	case deData:
	{
		Data* b = new Data;
		double _dVal = ((Value*)this)->dVal();
		b->count(sizeof(_dVal));
		memcpy(b->data(), &_dVal, sizeof(_dVal));
		return Value(b, deData);
	}
	case deDouble:
		return Value(((Value*)this)->dVal(), type);
	default:
		return Value(nullptr, type);
	}
}

Value Value::convertFromInt(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deString:
		return Value(new ustring(numberFormat(((Value*)this)->dVal(), 10, false, 0)), deString);
	case deBool:
		return Value(((Value*)this)->dVal() == 0 ? 0.0 : 1.0, deBool);
	case deSet:
	case deTurple:
	{
		Value result(nullptr, type);
		result.add(new Value(((Value*)this)->dVal(), deInt));
		return result;
	}
	case deData:
	{
		Int64 i = static_cast<Int64>(((Value*)this)->dVal());
		Data* b = new Data;
		b->count(sizeof(i));
		memcpy(b->data(), &i, sizeof(i));
		return Value(b, deData);
	}
	case deDouble:
	case deInt:
		return Value(((Value*)this)->dVal(), type);
	default:
		return Value(nullptr, type);
	}
}

Value Value::convertFromBool(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deString:
		return Value(new ustring(((Value*)this)->dVal() == 0 ? sFalse : sTrue), deString);
	case deSet:
	case deTurple:
	{
		Value result(nullptr, type);
		result.add(new Value(((Value*)this)->dVal(), deBool));
		return result;
	}
	case deData:
	{
		Data* b = new Data;
		b->count(sizeof(bool));
		bool i = ((Value*)this)->dVal() == 0 ? false : true;
		memcpy(b->data(), &i, sizeof(i));
		return Value(b, deData);
	}
	case deInt:
	case deDouble:
	case deBool:
		return Value(((Value*)this)->dVal(), type);
	default:
		return Value(nullptr, type);
	}
}

Value Value::convertFromString(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deDouble:
	case deInt:
	{
		double d = (double)scanNumber(((Value*)this)->sVal());
		return Value(d, type);
	}
	case deBool:
	{
		double d = (double)scanNumber(((Value*)this)->sVal()) == 0 ? 0 : 1;
		return Value(d, deBool);
	}
	case deData:
	{
		Data* b = new Data;
		ustring* _sVal = ((Value*)this)->sVal();
		if (_sVal && _sVal->count())
		{
			int c = _sVal->count() * sizeof(Uint32);
			b->count(c);
			memcpy(b->data(), _sVal->data(), c);
		}
		return Value(b, deData);
	}
	case deSet:
	case deTurple:
	{
		Value result(nullptr, type);
		ustring* _sVal = ((Value*)this)->sVal();
		result.add(new Value(_sVal ? (copyLink ? new ustring(*_sVal) : _sVal) : nullptr, deString));
		return result;
	}
	case deText:
	{
		ustring* _sVal = ((Value*)this)->sVal();
		Lines* t = _sVal ? new Lines(_sVal) : nullptr;
		return Value(t, deText);
	}
	case deString:
	case deLinked:
	{
		ustring* _sVal = ((Value*)this)->sVal();
		return Value(_sVal ? (copyLink ? new ustring(*_sVal) : _sVal) : nullptr, type);
	}
	default:
		return Value(nullptr, type);
	}
}

Value Value::convertFromData(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deInt:
	{
		Int64 d = 0;
		Data* _bVal = ((Value*)this)->bVal();
		if (_bVal) _bVal->getdata(0, &d, sizeof(d));
		return Value(static_cast<double>(d), deInt);
	}
	case deDouble:
	{
		double d = 0;
		Data* _bVal = ((Value*)this)->bVal();
		if (_bVal) _bVal->getdata(0, &d, sizeof(d));
		return Value(d, deDouble);
	}
	case deBool:
	{
		bool d = false;
		Data* _bVal = ((Value*)this)->bVal();
		if (_bVal) _bVal->getdata(0, &d, sizeof(d));
		return Value(static_cast<double>(d ? 1 : 0), deBool);
	}
	case deString:
	{
		ustring* s = new ustring;
		Data* _bVal = ((Value*)this)->bVal();
		if (_bVal && _bVal->count())
		{
			int c = _bVal->count() / sizeof(Uint32);
			int e = _bVal->count() % sizeof(Uint32);
			s->insert(0, (Uint32*)_bVal->data(), c);
			s->add(0);
			memcpy(s->data() + c, (Uint32*)_bVal->data() + c, e);
		}
		return Value(s, deString);
	}
	case deSet:
	case deTurple:
	{
		Data* _bVal = ((Value*)this)->bVal();
		Value result(nullptr, type);
		result.add(new Value(_bVal ? (copyLink ? new Data(*_bVal) : _bVal) : nullptr, deData));
		return result;
	}
	case deData:
	case deLinked:
	{
		Data* _bVal = ((Value*)this)->bVal();
		return Value(_bVal ? (copyLink ? new Data(*_bVal) : _bVal) : nullptr, type);
	}
	default:
		return Value(nullptr, type);
	}
}

Value Value::convertFromSetOrTurple(DataTagEnh type, bool copyLink, bool cloneValue) const
{
	switch (type)
	{
	case deValue:
		return Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deInt:
	case deDouble:
		return Value(static_cast<double>(count()), type);
	case deBool:
		return Value(count() == 0 ? 0.0 : 1.0, deBool);
	case deString:
		return Value(new ustring(numberFormat(count(), 10, false, 0)), deString);
	case deData:
	{
		Data* b = new Data;
		b->count(sizeof(double));
		double d = static_cast<double>(count());
		memcpy(b->data(), &d, sizeof(d));
		return Value(b, deData);
	}
	case deSet:
	case deTurple:
	{
		Value result(nullptr, _type);
		int c = count();
		if (c)
		{
			Value** d = cloneValue ? new Value*[c] : data();
			if (cloneValue)
			{
				for (int i = 0; i < c; i++)
				{
					Value* v = at(i);
					d[i] = v ? v->clone() : nullptr;
				}
			}
			result.insertInternal(0, data(), c);
			if (cloneValue) delete[] d;
		}
		return result;
	}
	default:
		return Value(nullptr, type);
	}
}

Value Value::convertFromLinkedOrImage(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deString:
	{
		ustring* s = dynamic_cast<ustring*>(((Value*)this)->lVal());
		Lines* l;
		if (!s)
		{
			l = dynamic_cast<Lines*>(((Value*)this)->lVal());
			if (!l) return Value(nullptr, type);
			s = l->njoin(sEOLn);
		}
		else if (copyLink) s = new ustring(*s);
		return Value(s, deString);
	}
	case deText:
	{
		ustring* s = dynamic_cast<ustring*>(((Value*)this)->lVal());
		if (s) return Value(new Lines(s), deText);
		Lines* l = dynamic_cast<Lines*>(((Value*)this)->lVal());
		return Value(l && copyLink ? new Lines(*l) : l, deText);
	}
	case deImage:
	{
		ImageData* id = dynamic_cast<ImageData*>(((Value*)this)->lVal());
		return Value(id && copyLink ? new ImageData(*id) : id, deString);
	}
	case deLinked:
	{
		Value result(nullptr, type);
		Linked* obj = ((Value*)this)->lVal();
		Linked* target = obj && copyLink ? (Linked*)obj->createInstance() : obj;
		if (target && copyLink) target->copyFields(obj);
		return Value(target, deLinked);
	}
	case deData:
	{
		Data* id = dynamic_cast<Data*>(((Value*)this)->lVal());
		return Value(id && copyLink ? new Data(*id) : id, deData);
	}
	case deSet:
	case deTurple:
	{
		Value result(nullptr, type);
		Linked* obj = ((Value*)this)->lVal();
		Linked* target = obj && copyLink ? (Linked*)obj->createInstance() : obj;
		if (target && copyLink) target->copyFields(obj);
		result.add(new Value(target, _type));
		return result;
	}
	default:
		return Value(nullptr, type);
	}
}

Value Value::convertFromValue(DataTagEnh type, bool copyLink, bool cloneValue) const
{
	Value* _vVal = ((Value*)this)->vVal();
	if (!_vVal) return Value(nullptr, type);
	return _vVal->convertTo(type, copyLink, cloneValue);
}

Value Value::convertFromText(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deString:
	{
		Lines* _tVal = ((Value*)this)->tVal();
		return Value(_tVal ? _tVal->njoin(sEOLn) : nullptr, deString);
	}
	case deSet:
	case deTurple:
	{
		Lines* _tVal = ((Value*)this)->tVal();
		Value result(nullptr, type);
		result.add(new Value(_tVal ? (copyLink ? new Lines(*_tVal) : _tVal) : nullptr, deText));
		return result;
	}
	case deText:
	{
		Lines* _tVal = ((Value*)this)->tVal();
		return Value(_tVal ? (copyLink ? new Lines(*_tVal) : _tVal) : nullptr, type);
	}
	case deData:
	{
		Data* b = new Data;
		Lines* _tVal = ((Value*)this)->tVal();
		ustring _sVal(_tVal ? _tVal->join(sEOLn) : "");
		if (_sVal.count())
		{
			int c = _sVal.count() * sizeof(Uint32);
			b->length(c);
			memcpy(b->data(), _sVal.data(), c);
		}
		return Value(b, deData);
	}
	case deLinked:
	{
		Lines* l = ((Value*)this)->tVal();
		return Value(l && copyLink ? new Lines(*l) : l, type);
	}
	default:
		return Value(nullptr, type);
	}
}

//-------------------------------------------------------------------------------------------------------
// n-версии вспомогательных методов (возвращают Value*)
//-------------------------------------------------------------------------------------------------------

Value* Value::nconvertFromDouble(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return new Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deInt:
		return new Value(static_cast<double>((Int64)(((Value*)this)->dVal())), deInt);
	case deString:
		return new Value(new ustring(numberFormat(((Value*)this)->dVal(), 10, true)), deString);
	case deBool:
		return new Value(((Value*)this)->dVal() == 0 ? 0.0 : 1.0, deBool);
	case deSet:
	case deTurple:
	{
		Value* result = new Value(nullptr, type);
		result->add(new Value(((Value*)this)->dVal(), deDouble));
		return result;
	}
	case deData:
	{
		Data* b = new Data;
		double _dVal = ((Value*)this)->dVal();
		b->count(sizeof(_dVal));
		memcpy(b->data(), &_dVal, sizeof(_dVal));
		return new Value(b, deData);
	}
	case deDouble:
		return new Value(((Value*)this)->dVal(), type);
	default:
		return new Value(nullptr, type);
	}
}

Value* Value::nconvertFromInt(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return new Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deString:
		return new Value(new ustring(numberFormat(((Value*)this)->dVal(), 10, false, 0)), deString);
	case deBool:
		return new Value(((Value*)this)->dVal() == 0 ? 0.0 : 1.0, deBool);
	case deSet:
	case deTurple:
	{
		Value* result = new Value(nullptr, type);
		result->add(new Value(((Value*)this)->dVal(), deInt));
		return result;
	}
	case deData:
	{
		Int64 i = static_cast<Int64>(((Value*)this)->dVal());
		Data* b = new Data;
		b->count(sizeof(i));
		memcpy(b->data(), &i, sizeof(i));
		return new Value(b, deData);
	}
	case deDouble:
	case deInt:
		return new Value(((Value*)this)->dVal(), type);
	default:
		return new Value(nullptr, type);
	}
}

Value* Value::nconvertFromBool(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return new Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deString:
		return new Value(new ustring(((Value*)this)->dVal() == 0 ? sFalse : sTrue), deString);
	case deSet:
	case deTurple:
	{
		Value* result = new Value(nullptr, type);
		result->add(new Value(((Value*)this)->dVal(), deBool));
		return result;
	}
	case deData:
	{
		Data* b = new Data;
		b->count(sizeof(bool));
		bool i = ((Value*)this)->dVal() == 0 ? false : true;
		memcpy(b->data(), &i, sizeof(i));
		return new Value(b, deData);
	}
	case deInt:
	case deDouble:
	case deBool:
		return new Value(((Value*)this)->dVal(), type);
	default:
		return new Value(nullptr, type);
	}
}

Value* Value::nconvertFromString(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return new Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deDouble:
	case deInt:
	{
		double d = (double)scanNumber(((Value*)this)->sVal());
		return new Value(d, type);
	}
	case deBool:
	{
		double d = (double)scanNumber(((Value*)this)->sVal()) == 0 ? 0 : 1;
		return new Value(d, deBool);
	}
	case deData:
	{
		Data* b = new Data;
		ustring* _sVal = ((Value*)this)->sVal();
		if (_sVal && _sVal->count())
		{
			int c = _sVal->count() * sizeof(Uint32);
			b->count(c);
			memcpy(b->data(), _sVal->data(), c);
		}
		return new Value(b, deData);
	}
	case deSet:
	case deTurple:
	{
		Value* result = new Value(nullptr, type);
		ustring* _sVal = ((Value*)this)->sVal();
		result->add(new Value(_sVal ? (copyLink ? new ustring(*_sVal) : _sVal) : nullptr, deString));
		return result;
	}
	case deText:
	{
		ustring* _sVal = ((Value*)this)->sVal();
		Lines* t = _sVal ? new Lines(_sVal) : nullptr;
		return new Value(t, deText);
	}
	case deString:
	case deLinked:
	{
		ustring* _sVal = ((Value*)this)->sVal();
		return new Value(_sVal ? (copyLink ? new ustring(*_sVal) : _sVal) : nullptr, type);
	}
	default:
		return new Value(nullptr, type);
	}
}

Value* Value::nconvertFromData(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return new Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deInt:
	{
		Int64 d = 0;
		Data* _bVal = ((Value*)this)->bVal();
		if (_bVal) _bVal->getdata(0, &d, sizeof(d));
		return new Value(static_cast<double>(d), deInt);
	}
	case deDouble:
	{
		double d = 0;
		Data* _bVal = ((Value*)this)->bVal();
		if (_bVal) _bVal->getdata(0, &d, sizeof(d));
		return new Value(d, deDouble);
	}
	case deBool:
	{
		bool d = false;
		Data* _bVal = ((Value*)this)->bVal();
		if (_bVal) _bVal->getdata(0, &d, sizeof(d));
		return new Value(static_cast<double>(d ? 1 : 0), deBool);
	}
	case deString:
	{
		ustring* s = new ustring;
		Data* _bVal = ((Value*)this)->bVal();
		if (_bVal && _bVal->count())
		{
			int c = _bVal->count() / sizeof(Uint32);
			int e = _bVal->count() % sizeof(Uint32);
			s->insert(0, (Uint32*)_bVal->data(), c);
			s->add(0);
			memcpy(s->data() + c, (Uint32*)_bVal->data() + c, e);
		}
		return new Value(s, deString);
	}
	case deSet:
	case deTurple:
	{
		Data* _bVal = ((Value*)this)->bVal();
		Value* result = new Value(nullptr, type);
		result->add(new Value(_bVal ? (copyLink ? new Data(*_bVal) : _bVal) : nullptr, deData));
		return result;
	}
	case deData:
	case deLinked:
	{
		Data* _bVal = ((Value*)this)->bVal();
		return new Value(_bVal ? (copyLink ? new Data(*_bVal) : _bVal) : nullptr, type);
	}
	default:
		return new Value(nullptr, type);
	}
}

Value* Value::nconvertFromSetOrTurple(DataTagEnh type, bool copyLink, bool cloneValue) const
{
	switch (type)
	{
	case deValue:
		return new Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deInt:
	case deDouble:
		return new Value(static_cast<double>(count()), type);
	case deBool:
		return new Value(count() == 0 ? 0.0 : 1.0, deBool);
	case deString:
		return new Value(new ustring(numberFormat(count(), 10, false, 0)), deString);
	case deData:
	{
		Data* b = new Data;
		b->count(sizeof(double));
		double d = static_cast<double>(count());
		memcpy(b->data(), &d, sizeof(d));
		return new Value(b, deData);
	}
	case deSet:
	case deTurple:
	{
		Value* result = new Value(nullptr, _type);
		int c = count();
		if (c)
		{
			Value** d = cloneValue ? new Value * [c] : data();
			if (cloneValue)
			{
				for (int i = 0; i < c; i++)
				{
					Value* v = at(i);
					d[i] = v ? v->clone() : nullptr;
				}
			}
			result->insertInternal(0, data(), c);
			if (cloneValue) delete[] d;
		}
		return result;
	}
	default:
		return new Value(nullptr, type);
	}
}

Value* Value::nconvertFromLinkedOrImage(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return new Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deString:
	{
		ustring* s = dynamic_cast<ustring*>(((Value*)this)->lVal());
		Lines* l;
		if (!s)
		{
			l = dynamic_cast<Lines*>(((Value*)this)->lVal());
			if (!l) return new Value(nullptr, type);
			s = l->njoin(sEOLn);
		}
		else if (copyLink) s = new ustring(*s);
		return new Value(s, deString);
	}
	case deText:
	{
		ustring* s = dynamic_cast<ustring*>(((Value*)this)->lVal());
		if (s) return new Value(new Lines(s), deText);
		Lines* l = dynamic_cast<Lines*>(((Value*)this)->lVal());
		return new Value(l && copyLink ? new Lines(*l) : l, deText);
	}
	case deImage:
	{
		ImageData* id = dynamic_cast<ImageData*>(((Value*)this)->lVal());
		return new Value(id && copyLink ? new ImageData(*id) : id, deString);
	}
	case deLinked:
	{
		Value result(nullptr, type);
		Linked* obj = ((Value*)this)->lVal();
		Linked* target = obj && copyLink ? (Linked*)obj->createInstance() : obj;
		if (target && copyLink) target->copyFields(obj);
		return new Value(target, deLinked);
	}
	case deData:
	{
		Data* id = dynamic_cast<Data*>(((Value*)this)->lVal());
		return new Value(id && copyLink ? new Data(*id) : id, deData);
	}
	case deSet:
	case deTurple:
	{
		Value* result = new Value(nullptr, type);
		Linked* obj = ((Value*)this)->lVal();
		Linked* target = obj && copyLink ? (Linked*)obj->createInstance() : obj;
		if (target && copyLink) target->copyFields(obj);
		result->add(new Value(target, _type));
		return result;
	}
	default:
		return new Value(nullptr, type);
	}
}

Value* Value::nconvertFromValue(DataTagEnh type, bool copyLink, bool cloneValue) const
{
	Value* _vVal = ((Value*)this)->vVal();
	if (!_vVal) return new Value(nullptr, type);
	return _vVal->nconvertTo(type, copyLink, cloneValue);
}

Value* Value::nconvertFromText(DataTagEnh type, bool copyLink) const
{
	switch (type)
	{
	case deValue:
		return new Value(const_cast<Value*>(copyLink ? this : clone()), deValue);
	case deString:
	{
		Lines* _tVal = ((Value*)this)->tVal();
		return new Value(_tVal ? _tVal->njoin(sEOLn) : nullptr, deString);
	}
	case deSet:
	case deTurple:
	{
		Lines* _tVal = ((Value*)this)->tVal();
		Value* result = new Value(nullptr, type);
		result->add(new Value(_tVal ? (copyLink ? new Lines(*_tVal) : _tVal) : nullptr, deText));
		return result;
	}
	case deText:
	{
		Lines* _tVal = ((Value*)this)->tVal();
		return new Value(_tVal ? (copyLink ? new Lines(*_tVal) : _tVal) : nullptr, type);
	}
	case deData:
	{
		Data* b = new Data;
		Lines* _tVal = ((Value*)this)->tVal();
		ustring _sVal(_tVal ? _tVal->join(sEOLn) : "");
		if (_sVal.count())
		{
			int c = _sVal.count() * sizeof(Uint32);
			b->length(c);
			memcpy(b->data(), _sVal.data(), c);
		}
		return new Value(b, deData);
	}
	case deLinked:
	{
		Lines* l = ((Value*)this)->tVal();
		return new Value(l && copyLink ? new Lines(*l) : l, type);
	}
	default:
		return new Value(nullptr, type);
	}
}

//-------------------------------------------------------------------------------------------------------
// Основные методы конверсии Value
//-------------------------------------------------------------------------------------------------------

Value Value::convertTo(DataTagEnh type, bool copyLink, bool cloneValue) const
{
	if (_type == type) 
	{
		// Возвращаем копию текущего объекта
		return *this;
	}

	if (type == deText && _type == deString) 
	{
		// Специальный случай: String -> Text
		ustring* _sVal = ((Value*)this)->sVal();
		Lines* t = _sVal ? new Lines(_sVal) : nullptr;
		return Value(t, deText);
	}

	if (type == deString && _type == deText) 
	{
		// Специальный случай: Text -> String
		Lines* _tVal = ((Value*)this)->tVal();
		return Value(_tVal ? _tVal->njoin(sEOLn) : nullptr, deString);
	}

	switch (_type) 
	{
	case deDouble:
		return convertFromDouble(type, copyLink);
	case deInt:
		return convertFromInt(type, copyLink);
	case deBool:
		return convertFromBool(type, copyLink);
	case deString:
		return convertFromString(type, copyLink);
	case deData:
		return convertFromData(type, copyLink);
	case deSet:
	case deTurple:
		return convertFromSetOrTurple(type, copyLink, cloneValue);
	case deLinked:
	case deImage:
		return convertFromLinkedOrImage(type, copyLink);
	case deValue:
		return convertFromValue(type, copyLink, cloneValue);
	case deText:
		return convertFromText(type, copyLink);
	case deNone:
	default:
		switch (type)
		{
		case deDouble:
		case deInt:
		case deBool:
			return Value(0.0, type);
		case deString:
			return Value(new ustring, type);
		case deData:
			return Value(new Data, type);
		case deText:
			return Value(new Lines, type);
		}
		Value v = Value();
		v._type = type;
		return v;
	}
}

Value* Value::nconvertTo(DataTagEnh type, bool copyLink, bool cloneValue) const
{
	if (_type == type) 
	{
		// Возвращаем клон текущего объекта
		return cloneValue ? new Value(*this) : (Value*)this;
	}

	if (type == deText && _type == deString) 
	{
		// Специальный случай: String -> Text
		ustring* _sVal = ((Value*)this)->sVal();
		Lines* t = _sVal ? new Lines(_sVal) : nullptr;
		return new Value(t, deText);
	}

	if (type == deString && _type == deText) 
	{
		// Специальный случай: Text -> String
		Lines* _tVal = ((Value*)this)->tVal();
		return new Value(_tVal ? _tVal->njoin(sEOLn) : nullptr, deString);
	}

	switch (_type) 
	{
	case deDouble:
		return nconvertFromDouble(type, copyLink);
	case deInt:
		return nconvertFromInt(type, copyLink);
	case deBool:
		return nconvertFromBool(type, copyLink);
	case deString:
		return nconvertFromString(type, copyLink);
	case deData:
		return nconvertFromData(type, copyLink);
	case deSet:
	case deTurple:
		return nconvertFromSetOrTurple(type, copyLink, cloneValue);
	case deLinked:
	case deImage:
		return nconvertFromLinkedOrImage(type, copyLink);
	case deValue:
		return nconvertFromValue(type, copyLink, cloneValue);
	case deText:
		return nconvertFromText(type, copyLink);
	case deNone:
	default:
		switch (type)
		{
		case deDouble:
		case deInt:
		case deBool:
			return new Value(0.0, type);
		case deString:
			return new Value(new ustring, type);
		case deData:
			return new Value(new Data, type);
		case deText:
			return new Value(new Lines, type);
		}
		Value* v = new Value();
		v->_type = type;
		return v;
	}
}

//-------------------------------------------------------------------------------------------------------
// Конкретные методы конверсии Value (удобный интерфейс)
//-------------------------------------------------------------------------------------------------------

Value Value::toString() const
{
	return convertTo(deString);
}

Value Value::toDouble() const
{
	return convertTo(deDouble);
}

Value Value::toInt() const
{
	return convertTo(deInt);
}

Value Value::toBool() const
{
	return convertTo(deBool);
}

Value Value::toData() const
{
	return convertTo(deData);
}

Value Value::toText() const
{
	return convertTo(deText);
}

Value Value::toValue(bool copyLink) const
{
	return convertTo(deValue, copyLink);
}

Value Value::toSet(bool copyLink, bool cloneValue) const
{
	return convertTo(deSet, copyLink, cloneValue);
}

Value Value::toTurple(bool copyLink, bool cloneValue) const
{
	return convertTo(deTurple, copyLink, cloneValue);
}

// n-версии Value
Value* Value::ntoString() const
{
	return nconvertTo(deString);
}

Value* Value::ntoDouble() const
{
	return nconvertTo(deDouble);
}

Value* Value::ntoInt() const
{
	return nconvertTo(deInt);
}

Value* Value::ntoBool() const
{
	return nconvertTo(deBool);
}

Value* Value::ntoData() const
{
	return nconvertTo(deData);
}

Value* Value::ntoText() const
{
	return nconvertTo(deText);
}

Value* Value::ntoValue(bool copyLink) const
{
	return nconvertTo(deValue, copyLink);
}

Value* Value::ntoSet(bool copyLink, bool cloneValue) const
{
	return nconvertTo(deSet, copyLink, cloneValue);
}

Value* Value::ntoTurple(bool copyLink, bool cloneValue) const
{
	return nconvertTo(deTurple, copyLink, cloneValue);
}

// Старый метод convert (для обратной совместимости)
Value& Value::convert(DataTagEnh type, bool copyLink, bool cloneValue)
{
	if (_type == type) return *this;
	return init(convertTo(type, copyLink, cloneValue));
}

//-------------------------------------------------------------------------------------------------------
// Методы конверсии DataTag (скрывают методы Value)
//-------------------------------------------------------------------------------------------------------

DataTag DataTag::convertTo(DataTagEnh type, bool copyLink, bool cloneValue) const
{
	// Создаем DataTag на основе результата конверсии Value
	Value converted = Value::convertTo(type);
	DataTag result(*this, converted, copyLink, cloneValue, converted.name());
	return result;
}

DataTag* DataTag::nconvertTo(DataTagEnh type, bool copyLink, bool cloneValue) const
{
	Value converted = Value::convertTo(type);
	DataTag* result = new DataTag(*this, converted, copyLink, cloneValue, converted.name());
	return result;
}

// Конкретные методы конверсии DataTag
DataTag DataTag::toString() const
{
	return convertTo(deString);
}

DataTag DataTag::toDouble() const
{
	return convertTo(deDouble);
}

DataTag DataTag::toInt() const
{
	return convertTo(deInt);
}

DataTag DataTag::toBool() const
{
	return convertTo(deBool);
}

DataTag DataTag::toData() const
{
	return convertTo(deData);
}

DataTag DataTag::toText() const
{
	return convertTo(deText);
}

DataTag DataTag::toValue(bool copyLink) const
{
	return convertTo(deValue, copyLink);
}

DataTag DataTag::toSet(bool copyLink, bool cloneValue) const
{
	return convertTo(deSet, copyLink, cloneValue);
}

DataTag DataTag::toTurple(bool copyLink, bool cloneValue) const
{
	return convertTo(deTurple, copyLink, cloneValue);
}

// n-версии DataTag
DataTag* DataTag::ntoString() const
{
	return nconvertTo(deString);
}

DataTag* DataTag::ntoDouble() const
{
	return nconvertTo(deDouble);
}

DataTag* DataTag::ntoInt() const
{
	return nconvertTo(deInt);
}

DataTag* DataTag::ntoBool() const
{
	return nconvertTo(deBool);
}

DataTag* DataTag::ntoData() const
{
	return nconvertTo(deData);
}

DataTag* DataTag::ntoText() const
{
	return nconvertTo(deText);
}

DataTag* DataTag::ntoValue(bool copyLink) const
{
	return nconvertTo(deValue, copyLink);
}

DataTag* DataTag::ntoSet(bool copyLink, bool cloneValue) const
{
	return nconvertTo(deSet, copyLink, cloneValue);
}

DataTag* DataTag::ntoTurple(bool copyLink, bool cloneValue) const
{
	return nconvertTo(deTurple, copyLink, cloneValue);
}

//-------------------------------------------------------------------------------------------------------
// Остальные методы Value (без изменений)
//-------------------------------------------------------------------------------------------------------

void Value::internalInit(const char* c)
{
	_type = deString;
	_sVal = new ustring(c);
	tagLink(_sVal);
}

void Value::internalInit(double v, DataTagEnh type)
{
	_type = type;
	_dVal = v;
	if (_type == deTurple) isSorting(true);
}

void Value::internalInit(Linked* l, DataTagEnh type)
{
	if (l == this) tagSet(&l, ((Value*)l)->clone());
	_type = type;
	_lVal = l;
	tagLink(_lVal);
	if (type == deValue && l) ((Value*)l)->lroot()->add(this);
	if (_type == deTurple) isSorting(true);
}

Value vZero;
void Value::internalInit(const Value& vv, bool copyLink, bool cloneValue)
{
	Value* v = (Value*)(&vv ? &vv : &vZero);
	if (v == this) return;
	_type = v->_type;
	_compare = v->_compare;
	_isAscending = v->_isAscending;
	switch (_type)
	{
	case deBool:
	case deInt:
	case deDouble:
		_dVal = v->dVal();
		break;
	case deString:
		_pVal = v->sVal() ? new ustring(*v->sVal()) : nullptr;
		tagLink(_pVal);
		break;
	case deText:
		_pVal = v->tVal() ? new Lines(*v->tVal()) : nullptr;
		tagLink(_pVal);
		break;
	case deData:
		_pVal = v->bVal() ? new Data(*v->bVal()) : nullptr;
		tagLink(_pVal);
		break;
	case deLinked:
	case deImage:
		_pVal = v->_pVal;
		tagLink(_pVal);
		break;
	case deValue:
	{
		if (copyLink)
		{
			Value* l = v->lvalue();
			_vVal = l ? l->clone() : nullptr;
		}
		else _vVal = v->_vVal;
		tagLink(_vVal);
		if (_vVal) _vVal->lroot()->add(this);
		break;
	}
	case deTurple:
		_isSorting = true;
		[[fallthrough]];
	case deSet:
	{
		int c = v->count();
		if (c)
		{
			Value** d = data(), **s = v->data();
			if (cloneValue)
			{
				count(c);
				for (int i = 0; i < c; i++, d++, s++)
				{
					Value* v = new Value(**s);
					tagSet(d, v);
				}
			}
			else
			{
				length(c);
				copyPtr(d, s, c);
				initPtr(d, c);
			}
		}
		break;
	}
	}
}

Value::Value(const char* c, ustring* name)
{
	internalInit(c);
	this->name(name);
}

Value::Value(double v, DataTagEnh type, ustring* name)
{
	internalInit(v, type);
	this->name(name);
}

Value::Value(Linked* l, DataTagEnh type, ustring* name)
{
	internalInit(l, type);
	this->name(name);
}

Value::Value(const Value& v, bool copyLink, bool cloneValue, ustring* name)
{
	internalInit(v, copyLink, cloneValue);
	this->name(name);
}

Value::~Value()
{
	tagFree(_name);
	if (needLink(_type)) tagFree(_pVal);
	tagFree(_lroot);
}

Value Value::value()
{
	return _type == deValue ? (vVal() ? *vVal()->lvalue() : Value()) : *this;
}

int Value::indexValue(Value* v)
{
	if (deTurple) return indexSort(v);
	int i = find(v);
	if (i < 0) i = ~count();
	return i;
}

Value Value::get(int i)
{
	if (_type == deText)
	{
		Lines* _tVal = tVal();
		ustring* s = _tVal && (i >= 0 && i < _tVal->count()) ? new ustring(*_tVal->at(i)) : nullptr;
		return Value(s, deString);
	}
	if (_type == deValue)
	{
		Value* v = lvalue();
		return v ? v->get(i) : Value();
	}
	if (_type == deSet || _type == deTurple)
	{
		if (i < 0) return Value();
		if (i >= count()) return Value();
		return Value(*_data[i]);
	}
	if (_type == deString)
	{
		ustring* s = sVal();
		if (!s || i < 0) return Value((double)0, deInt);
		return new Value(static_cast<double>(s->at(i)), deInt);
	}
	if (_type == deData)
	{
		Data* d = (Data*)pVal();
		if (!d || i < 0) return Value((double)0, deValue);
		return new Value(static_cast<double>(d->at(i)), deDouble);
	}
	return Value();
}

Value* Value::nget(int i)
{
	if (_type == deText)
	{
		Lines* _tVal = tVal();
		ustring* s = _tVal && (i >= 0 && i < _tVal->count()) ? new ustring(*_tVal->at(i)) : nullptr;
		return s ? new Value(s, deString) : nullptr;
	}
	if (_type == deValue)
	{
		Value* v = lvalue();
		return v ? v->nget(i) : nullptr;
	}
	if (_type == deSet || _type == deTurple)
	{
		if (i < 0) return nullptr;
		if (i >= count()) return new Value;
		return _data[i]->clone();
	}
	if (_type == deString)
	{
		ustring* s = sVal();
		if (!s || i < 0) return nullptr;
		return new Value(static_cast<double>(s->at(i)), deInt);
	}
	if (_type == deData)
	{
		Data* d = bVal();
		if (!d || i < 0) return nullptr;
		return new Value(static_cast<double>(d->at(i)), deDouble);
	}
	return nullptr;
}

bool Value::nset(int i, Value* v)
{
	if (_type == deText)
	{
		Lines* l = tVal();
		if (!l || i < 0) return false;
		Value x = v->toString();
		l->at(i, x.sVal() ? x.sVal() : new ustring());
		return true;
	}
	if (_type == deData)
	{
		Data* d = bVal();
		if (!d || i < 0) return false;
		if (d) d->at(i, static_cast<char>(v->asDouble())); else return false;
		return true;
	}
	if (_type == deValue)
	{
		Value* vv = lvalue();
		return vv ? vv->nset(i, v) : false;
	}
	if (_type == deSet || _type == deTurple)
	{
		if (i < 0) return false;
		at(i, v);
		return true;
	}
	if (_type == deString)
	{
		ustring* _sVal = sVal();
		if (!_sVal || i < 0) return false;
		_sVal->at(i, static_cast<Uint32>(v->asDouble()));
		return true;
	}
	return false;
}

Value vTemp;
Value* Value::nget(ustring* n)
{
	if (!n) return nullptr;
	if (_type == deValue)
	{
		Value* vv = lvalue();
		return vv ? vv->nget(n) : nullptr;
	}
	if (_type == deTurple)
	{
		vTemp.lname(n);
		int i = indexValue(&vTemp);
		return i >= 0 ? _data[i]->clone() : nullptr;
	}
	if (_type == deSet)
	{
		for (int i = 0, c = count(); i < c; i++)
		{
			ustring* s = at(i)->name();
			if (*n == *s) return _data[i]->clone();
		}
	}
	return nullptr;
}

bool Value::nset(ustring* n, Value* v)
{
	if (!n) return false;
	if (_type == deValue)
	{
		Value* vv = lvalue();
		return vv ? vv->nset(n, v) : false;
	}
	if (_type == deTurple)
	{
		v->name(n);
		int i = indexValue(v);
		if (i >= 0) tagSet(&_data[i], v); else insert(~i, &v, 1);
		if (v) v->lroot()->add(this);
		return true;
	}
	if (_type == deSet)
	{
		v->name(n);
		for (int i = 0, c = count(); i < c; i++)
		{
			ustring* s = at(i)->name();
			if (*n == *s)
			{
				tagSet(data() + i, v);
				if (v) v->lroot()->add(this);
				return true;
			}
		}
		add(v);
		return true;
	}
	return false;
}

Value& Value::init()
{
	clearWithoutName();
	return *this;
}

Value& Value::init(const char* c)
{
	clearWithoutName();
	internalInit(c);
	return *this;
}

Value& Value::init(double v, DataTagEnh type)
{
	clearWithoutName();
	internalInit(v, type);
	return *this;
}

Value& Value::init(Linked* l, DataTagEnh type)
{
	tagLink(l);
	clearWithoutName();
	internalInit(l, type);
	tagFree(l);
	return *this;
}

Value& Value::init(const Value& v, bool copyLink, bool cloneValue)
{
	if (&v == this) return *this;
	clearWithoutName();
	internalInit(v, copyLink, cloneValue);
	return *this;
}

ustring* Value::nasTitle() const
{
	if (_type == deValue) return _vVal ? _vVal->nasTitle() : new ustring();
	if (_type == deLinked)
	{
		Linked* _lVal = ((Value*)this)->lVal();
		DataValue* v = dynamic_cast<DataValue*>(_lVal);
		if (v && v->hasValue()) return v->value()->nasTitle();
		return new ustring();
	}
	if (_type == deSet || _type == deTurple)
	{
		ustring* s = new ustring("{");
		for (int i = 0, c = count(); i < c; i++) *s += i > 0 ? sColumnSpace + at(i)->asString() : at(i)->asString();
		*s += "}";
		return s;
	}
	Value x = convertTo(deString);
	ustring* res = x.sVal();
	x._sVal = nullptr;
	if (res) res->dirZeroLink();
	return res;
}

ustring Value::asTitle() const
{
	Value* _vVal = ((Value*)this)->vVal();
	if (_type == deValue) return _vVal ? _vVal->asTitle() : ustring();
	if (_type == deLinked)
	{
		DataValue* v = dynamic_cast<DataValue*>(((Value*)this)->lVal());
		if (v && v->hasValue()) return v->value()->asTitle();
		return ustring();
	}
	if (_type == deSet || _type == deTurple)
	{
		ustring s = "{";
		for (int i = 0, c = count(); i < c; i++) s += i > 0 ? sColumnSpace + at(i)->asString() : at(i)->asString();
		return s + "}";
	}
	Value x = convertTo(deString);
	return ustring(*x.sVal());
}

Lines* Value::nasTitleLines() const
{
	if (_type == deText) return new Lines(*((Value*)this)->tVal());
	ustring* title = nasTitle();
	Lines* res = new Lines(title);
	tagFree(title);
	return res;
}

Lines Value::asTitleLines() const
{
	if (_type == deText) return Lines(*((Value*)this)->tVal());
	ustring* title = nasTitle();
	Lines res(title);
	tagFree(title);
	return res;
}

ustring Value::asString() const
{
	Value v = toString();
	return ustring(*v.sVal());
}

ustring* Value::nasString() const
{
	Value* v = ntoString();
	ustring* res = v->sVal();
	v->_sVal = nullptr;
	delete v;
	if (res) res->dirZeroLink();
	return res;
}

Lines Value::asLines() const
{
	Value v = toText();
	return Lines(*v.tVal());
}

Lines* Value::nasLines() const
{
	Value* v = ntoText();
	Lines* res = v->tVal();
	v->_tVal = nullptr;
	delete v;
	if (res) res->dirZeroLink();
	return res;
}

Data* Value::nasData() const
{
	Value* v = ntoData();
	Data* res = v->bVal();
	v->_bVal = nullptr;
	delete v;
	if (res) res->dirZeroLink();
	return res;
}

Data Value::asData() const
{
	Value v = toData();
	return Data(*v.bVal());
}

double Value::asDouble() const
{
	Value v = toDouble();
	return v.dVal();
}

Int64 Value::asInt() const
{
	Value v = toInt();
	return static_cast<Int64>(v.dVal());
}

bool Value::asBool() const
{
	Value v = toBool();
	return v.dVal() != 0;
}

void Value::initPtr(Value* const& ptr) noexcept
{
	tagLink(ptr);
	if (ptr) ptr->root(this);
}

void Value::initPtr(Value** ptr, int count) noexcept
{
	for (int i = 0; i < count; i++)
	{
		Value* v = ptr[i];
		tagLink(v);
		if (v) v->root(this);
	}
}

void Value::saveFieldsInternal(ustring& buffer, int tab, LSArray* classes) const
{
	saveInt(buffer, tab, "type", (int)_type);
	switch (_type)
	{
	case deString:
		saveClass<ustring*>(buffer, tab, "sVal", ((Value*)this)->sVal(), classes);
		break;
	case deText:
		saveClass<Lines*>(buffer, tab, "tVal", ((Value*)this)->tVal(), classes);
		break;
	case deData:
		saveClass<Data*>(buffer, tab, "bVal", ((Value*)this)->bVal(), classes);
		break;
	case deValue:
		saveClass<Value*>(buffer, tab, "vVal", ((Value*)this)->vVal(), classes);
		break;
	case deLinked:
		saveClass<Linked*>(buffer, tab, "lVal", ((Value*)this)->lVal(), classes);
		break;
	case deBool:
	case deDouble:
	case deInt:
		dvStruct& _structVal = ((Value*)this)->dValStruct();
		saveUInt(buffer, tab, "dVal_a", _structVal.a);
		saveUInt(buffer, tab, "dVal_b", _structVal.b);
		break;
	}
}

void Value::copyFields(const void* a)
{
	VALUE_CLASS::copyFields(a);
	Value* v = (Value*)a;
	tagSet(&_root, v->_root);
	_type = v->_type;
	switch (_type)
	{
	case deString:
	case deText:
	case deData:
	case deValue:
	case deLinked:
	{
		Linked* l = nullptr;
		Linked* _lVal = v->lVal();
		if (_lVal)
		{
			l = (Linked*)_lVal->createInstance();
			l->copyFields(_lVal);
		}
		tagSet(&this->_lVal, l);
		break;
	}
	case deBool:
	case deDouble:
	case deInt:
		break;
	default:
		break;
	}

}

void Value::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	VALUE_CLASS::saveFields(buffer, tab, classes);
	saveClass<Value*>(buffer, tab, "root", _root, classes);
	saveFieldsInternal(buffer, tab, classes);
}

bool Value::loadFieldsInternal(JSONData* data, LS2Array* classes)
{
	if (!loadInt((int&)_type, data, "type")) return false;
	switch (_type)
	{
	case deString:
		ustring* s;
		if (!loadClass<ustring*>(s, data, "sVal", classes)) return false;
		tagSet(&_sVal, s);
		break;
	case deText:
		Lines* t;
		if (!loadClass<Lines*>(t, data, "tVal", classes)) return false;
		tagSet(&_tVal, t);
		break;
	case deData:
		Data* b;
		if (!loadClass<Data*>(b, data, "bVal", classes)) return false;
		tagSet(&_bVal, b);
		break;
	case deValue:
		Value* v;
		if (!loadClass<Value*>(v, data, "vVal", classes)) return false;
		tagSet(&_vVal, v);
		break;
	case deLinked:
		Linked* l;
		if (!loadClass<Linked*>(l, data, "lVal", classes)) return false;
		tagSet(&_lVal, l);
		break;
	case deBool:
	case deDouble:
	case deInt:
		if (!loadUInt(_structVal.a, data, "dVal_a")) return false;
		if (!loadUInt(_structVal.a, data, "dVal_b")) return false;
		break;
	case deNone:
		break;
	default:
		return false;
	}
	return true;
}

bool Value::loadFields(JSONData* data, LS2Array* classes)
{
	if (!VALUE_CLASS::loadFields(data, classes)) return false;
	Value* r;
	if (!loadClass<Value*>(r, data, "root", classes)) return false;
	tagSet(&_root, r);
	if (!loadFieldsInternal(data, classes)) return false;
	return true;
}

//-------------------------------------------------------------------------------------------------------

void DataTag::thisClear()
{
	tagSet(&_lines, nullptr);
	tagSet(&_vTrue, nullptr);
	tagSet(&_vFalse, nullptr);
	tagSet(&_image, nullptr);
}

void DataTag::update()
{
	tagSet(&_lines, nasTitleLines());
	if (!_lines) _lines = new Lines; else if (_length && _length != INT_MAX)
	{
		for (int i = 0, c = _lines->count(); i < c; i++)
		{
			ustring* s = _lines->at(i);
			if (_length < 0 || s->count() > _length) s->count(_length);
		}
	}
	_lines->history(new History);
}

DataTag dtZero;
void DataTag::thisInit(const DataTag& vv)
{
	DataTag* v = (DataTag*)(&vv ? &vv : &dtZero);
	if (v == this) return;
	tagSet(&_vTrue, v->_vTrue);
	tagSet(&_vFalse, v->_vFalse);
	tagSet(&_image, v->_image);
	_length = v->_length;
	_digitsAfterPoint = v->_digitsAfterPoint;
	_normalMode = v->_normalMode;
	_minimum = v->_minimum;
	_maximum = v->_maximum;
	_radix = v->_radix;
	update();
}

ustring* DataTag::nasTitle() const
{
	ustring* s;
	if ((deNumber & _type) != 0) s = new ustring(numberFormat(((Value*)this)->dVal(), radix(), normalMode(), digitsAfterPoint(), minimum(), maximum()));
	else if (_type == deBool) s = new ustring(((Value*)this)->dVal() != 0 ? *vTrue() : *vFalse());
	else s = Value::nasTitle();
	if (_length > 0 && s->count() > _length) s->count(_length);
	return s;
}

ustring DataTag::asTitle() const
{
	ustring s;
	if ((deNumber & _type) != 0) s = numberFormat(((Value*)this)->dVal(), radix(), normalMode(), digitsAfterPoint(), minimum(), maximum());
	else if (_type == deBool) s = ustring(((Value*)this)->dVal() != 0 ? *vTrue() : *vFalse());
	else s = Value::asTitle();
	return s;
}

void DataTag::internalInit()
{
	update();
}

void DataTag::internalInit(const DataTag& v, bool copyLink, bool cloneValue)
{
	Value::internalInit(v, copyLink, cloneValue);
	thisInit(v);
	update();
}

void DataTag::internalInit(const char* s)
{
	Value::internalInit(s);
	update();
}

void DataTag::internalInit(Linked* l, DataTagEnh type)
{
	Value::internalInit(l, type);
	update();
}

void DataTag::internalInit(double v, DataTagEnh type)
{
	Value::internalInit(v, type);
	update();
}

void DataTag::clear()
{
	Value::clear();
	thisClear();
}

void DataTag::clearWithoutName()
{
	Value::clearWithoutName();
	thisClear();
}

DataTag& DataTag::init()
{
	clearWithoutName();
	internalInit();
	return *this;
}

DataTag& DataTag::init(const DataTag& v, bool copyLink, bool cloneValue)
{
	clearWithoutName();
	internalInit(v, copyLink, cloneValue);
	return *this;
}

DataTag& DataTag::init(const char* c)
{
	clearWithoutName();
	internalInit(c);
	return *this;
}

DataTag& DataTag::init(double v, DataTagEnh type)
{
	clearWithoutName();
	internalInit(v, type);
	return *this;
}

DataTag& DataTag::init(Linked* l, DataTagEnh type)
{
	tagLink(l);
	clearWithoutName();
	internalInit(l, type);
	tagFree(l);
	return *this;
}

DataTag& DataTag::setValue()
{
	Value::init();
	update();
	return *this;
}

DataTag& DataTag::setValue(const Value& v, bool copyLink, bool cloneValue)
{
	Value::init(v, copyLink, cloneValue);
	update();
	return *this;
}

DataTag& DataTag::setValue(const char* c)
{
	Value::init(c);
	update();
	return *this;
}

DataTag& DataTag::setValue(double v, DataTagEnh type)
{
	Value::init(v, type);
	update();
	return *this;
}

DataTag& DataTag::setValue(Linked* l, DataTagEnh type)
{
	Value::init(l, type);
	update();
	return *this;
}

DataTag::~DataTag()
{
	tagFree(_vTrue);
	tagFree(_vFalse);
	tagFree(_lines);
	tagFree(_image);
}

Lines* DataTag::lines()
{
	if (!_lines) update();
	return _lines;
}

void DataTag::lines(Lines* l, bool saveHistory, Vector2I se, Vector2I ss, bool square, bool insertMode)
{
	if (l == _lines) return;
	if (_lines && (!_lines->history() || !saveHistory))
	{
		tagSet(&_lines, l);
		_lines->history(new History);
		validate();
		return;
	}
	if (!_lines)
	{
		tagSet(&_lines, new Lines);
		_lines->history(new History);
	}
	_lines->eventStart(ss, se, square, insertMode);
	for (int i = _lines->count() - 1; i >= 0; i--)
	{
		_lines->operNew(hoDel, i, _lines->at(i));
		_lines->remove(i, 1);
	}
	_lines->isSorting(l->isSorting());
	_lines->fill(l->fill());
	for (int i = 0, c = l->count(); i < c ; i++)
	{
		_lines->operNew(hoIns, i, l->at(i));
		_lines->insert(i, l->at(i));
	}
	validate();
	_lines->eventEnd(Z_V2I, Z_V2I, square, insertMode);
}

Value& DataTag::convert(DataTagEnh type, bool copyLink, bool cloneValue)
{
	if (_type == type) return *this;
	return init(convertTo(type, copyLink, cloneValue));
}

void DataTag::validate()
{
	DataTagEnh t = type();

	if (t == deNone || t == deImage) return;
	if (t == deLinked) return;
	if (!_lines)
	{
		tagSet(&_lines, new Lines);
		_lines->history(new History);
	}
	History* h = _lines->history();
	tagLink(h);
	if (t == deText)
	{
		setValue(_lines->clone(), deText);
	}
	else if (t == deBool)
	{
		if (_lines->count() <= 0) setValue((double)0.0, deBool);
		else
		{
			ustring* v = _lines->at(0);
			bool t = *v == *vTrue();
			setValue((double)t, deBool);
		}
		update();
	}
	else if (t == deString)
	{
		setValue(_lines->njoin(sEOLn), deString);
	}
	else if ((t & deNumber) != 0)
	{
		if (_lines->count() <= 0) init((double)0.0, t);
		else
		{
			NumRetVal res = scanNumber(_lines->at(0));
			setValue((double)res, t);
		}
		update();
	}
	_lines->history(h);
	tagFree(h);
}

void DataTag::copyFields(const void* a)
{
	Value::copyFields(a);
	DataTag* dt = (DataTag*)a;
	_length = dt->_length;
	_digitsAfterPoint = dt->_digitsAfterPoint;
	_normalMode = dt->_normalMode;
	_minimum = dt->_minimum;
	_maximum = dt->_maximum;
	_radix = dt->_radix;
	tagSet(&_vTrue, !dt->_vTrue || dt->_vTrue->_global ? dt->_vTrue : new ustring(*dt->_vTrue));
	tagSet(&_vFalse, !dt->_vFalse || dt->_vFalse->_global ? dt->_vFalse : new ustring(*dt->_vFalse));
	tagSet(&_lines, new Lines(*dt->_lines));
	tagSet(&_image, dt->_image);
}

void DataTag::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	VALUE_CLASS::saveFields(buffer, tab, classes);
	saveClass<DataTag*>(buffer, tab, "root", (DataTag*)_root, classes);
	saveFieldsInternal(buffer, tab, classes);
	saveInt(buffer, tab, "length", _length);
	saveInt(buffer, tab, "digitsAfterPoint", _digitsAfterPoint);
	saveBool(buffer, tab, "normalMode", _normalMode);
	saveUInt(buffer, tab, "min_a", _min.a);
	saveUInt(buffer, tab, "min_b", _min.b);
	saveUInt(buffer, tab, "max_a", _max.a);
	saveUInt(buffer, tab, "max_b", _max.b);
	saveInt(buffer, tab, "radix", _radix);
	saveClass<ustring*>(buffer, tab, "vTrue", _vTrue, classes);
	saveClass<ustring*>(buffer, tab, "vFalse", _vFalse, classes);
	saveClass<Lines*>(buffer, tab, "lines", _lines, classes);
	saveClass<ImageData*>(buffer, tab, "image", _image, classes);
}

bool DataTag::loadFields(JSONData* data, LS2Array* classes)
{
	if (!VALUE_CLASS::loadFields(data, classes)) return false;
	DataTag* r;
	if (!loadClass<DataTag*>(r, data, "root", classes)) return false;
	tagSet(&_root, r);
	if (!loadFieldsInternal(data, classes)) return false;
	if (!loadInt(_length, data, "length")) return false;
	if (!loadInt(_digitsAfterPoint, data, "digitsAfterPoint")) return false;
	if (!loadBool(_normalMode, data, "normalMode")) return false;
	if (!loadUInt(_min.a, data, "min_a")) return false;
	if (!loadUInt(_min.b, data, "min_b")) return false;
	if (!loadUInt(_max.a, data, "max_a")) return false;
	if (!loadUInt(_max.b, data, "max_b")) return false;
	if (!loadInt(_radix, data, "radix")) return false;
	ustring* t;
	if (!loadClass<ustring*>(t, data, "vTrue", classes)) return false;
	tagSet(&_vTrue, t);
	ustring* f;
	if (!loadClass<ustring*>(f, data, "vFalse", classes)) return false;
	tagSet(&_vFalse, f);
	Lines* l;
	if (!loadClass<Lines*>(l, data, "lines", classes)) return false;
	tagSet(&_lines, l);
	ImageData* im;
	if (!loadClass<ImageData*>(im, data, "image", classes)) return false;
	tagSet(&_image, l);
	return true;
}
