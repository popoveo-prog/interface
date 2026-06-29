#pragma once

#include <filesystem>
#include <string>
#include <fstream>
#include <windows.h>
#include <algorithm>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <type_traits>
#include <io.h>
#include <sys/stat.h>
#include <string.h>
#include <wchar.h>
#include <stdexcept>
#include <system_error>
#include <srell.hpp>
#include <shlwapi.h>
#include <aclapi.h>
#include <vector>

#pragma comment(lib, "shlwapi.lib")   // для PathFindFileNameW, PathFindExtensionW
#pragma comment(lib, "advapi32.lib")  // для GetNamedSecurityInfoW, LookupAccountSidW
#pragma comment(lib, "version.lib")   // для GetFileVersionInfoSizeW, GetFileVersionInfoW, VerQueryValueW

#include "Dim.hpp"

using std::isinf;
using std::isnan;

double PINF = std::numeric_limits<double>::infinity();
double NINF = -std::numeric_limits<double>::infinity();

PointPositionValue getPointPosition(float x0, float y0, float x1, float y1, float pX, float pY, float dC, bool inRect, bool checkAngles)
{
	PointPositionValue result = { ppNone, pX, pY };

	if (x0 > x1 || y0 > y1) return result;
	if ((pX >= x0 && pX <= x1 && pY >= y0 && pY <= y1) != inRect) return result;

	float dx, dy;

	if (checkAngles)
	{
		// Проверка углов (с левого верхнего по чаовой стрелке)
		float dCSquared = dC * dC;

		// Левый верхний угол
		dx = pX - x0;
		dy = pY - y0;
		if (dx * dx + dy * dy <= dCSquared)
		{
			result.pointPosition = ppLeftTop;
			result.x = x0;
			result.y = y0;
			return result;
		}

		// Правый верхний угол
		dx = pX - x1;
		if (dx * dx + dy * dy <= dCSquared)
		{
			result.pointPosition = ppRightTop;
			result.x = x1;
			result.y = y0;
			return result;
		}

		// Правый нижний угол
		dy = pY - y1;
		if (dx * dx + dy * dy <= dCSquared)
		{
			result.pointPosition = ppRightBottom;
			result.x = x1;
			result.y = y1;
			return result;
		}

		// Левый нижний угол
		dx = pX - x0;
		if (dx * dx + dy * dy <= dCSquared)
		{
			result.pointPosition = ppLeftBottom;
			result.x = x0;
			result.y = y1;
			return result;
		}
	}

	// Проверка сторон (с верхней по часовой стрелке)

	// Верхняя сторона
	if (pX >= x0 && pX <= x1)
	{
		if (std::abs(pY - y0) <= dC)
		{
			result.pointPosition = ppTop;
			result.x = pX;
			result.y = y0;
			return result;
		}
	}

	// Правая сторона
	if (pY >= y0 && pY <= y1)
	{
		if (std::abs(pX - x1) <= dC)
		{
			result.pointPosition = ppRight;
			result.x = x1;
			result.y = pY;
			return result;
		}
	}

	// Нижняя сторона
	if (pX >= x0 && pX <= x1)
	{
		if (std::abs(pY - y1) <= dC)
		{
			result.pointPosition = ppBottom;
			result.x = pX;
			result.y = y1;
			return result;
		}
	}

	// Левая сторона
	if (pY >= y0 && pY <= y1)
	{
		if (std::abs(pX - x0) <= dC)
		{
			result.pointPosition = ppLeft;
			result.x = x0;
			result.y = pY;
			return result;
		}
	}

	return result;
}

static string replaceAll(string& text, const string& old_substring, const string& new_substring)
{
	string result = text;
	size_t position = 0;
	while ((position = result.find(old_substring, position)) != -1)
	{
		result.replace(position, old_substring.length(), new_substring);
		position += new_substring.length();
	}
	return result;
}

static ustring replaceAll(ustring& text, const ustring& old_substring, const ustring& new_substring)
{
	ustring result = text;
	int position = 0;
	while ((position = result.find(old_substring, position)) != -1)
	{
		result.remove(position, old_substring.count());
		result.insert(position, new_substring);
		position += new_substring.count();
	}
	return result;
}

static ustring* nreplaceAll(ustring& text, const ustring& old_substring, const ustring& new_substring)
{
	ustring* result = new ustring(text);
	int position = 0;
	while ((position = result->find(old_substring, position)) != -1)
	{
		result->remove(position, old_substring.count());
		result->insert(position, new_substring);
		position += new_substring.count();
	}
	return result;
}

//-----------------------------------------------------------------------------------

HistoryOper* HistoryOper::clone() const
{
	HistoryOper* res = new HistoryOper;
	res->_type = _type;
	res->_pos = _pos;
	res->_before = _before ? new ustring(*_before) : nullptr;
	res->_after = _after ? new ustring(*_after) : nullptr;
	tagLink(res->_before);
	tagLink(res->_after);
	return res;
}
void HistoryOper::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	saveInt(buffer, tab, "type", _type);
	saveInt(buffer, tab, "pos", _pos);
	saveClass<ustring*>(buffer, tab, "before", _before, classes);
	saveClass<ustring*>(buffer, tab, "after", _after, classes);
}

bool HistoryOper::loadFields(JSONData* data, LS2Array* classes)
{
	if (!loadInt((int&)_type, data, "type")) return false;
	if (!loadInt(_pos, data, "pos")) return false;
	ustring *a, *b;
	if (!loadClass<ustring*>(b, data, "before", classes)) return false;
	if (!loadClass<ustring*>(a, data, "after", classes)) return false;
	tagSet(&_before, b);
	tagSet(&_after, a);
	return true;
}

void HistoryEvent::copyFields(const void* x)
{
	HISTORYOPERS::copyFields(x);
	const HistoryEvent* he = (HistoryEvent*)x;
	_ssStart = he->_ssStart;
	_seStart = he->_seStart;
	_sqStart = he->_sqStart;
	_insStart = he->_insStart;
	_ssEnd = he->_ssEnd;
	_seEnd = he->_seEnd;
	_sqEnd = he->_sqEnd;
	_insEnd = he->_insEnd;
	_operNumber = he->_operNumber;
}

void HistoryEvent::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	HistoryEventArray::saveFields(buffer, tab, classes);
	saveVector2I(buffer, tab, "ssStart", _ssStart);
	saveVector2I(buffer, tab, "seStart", _seStart);
	saveBool(buffer, tab, "sqStart", _sqStart);
	saveBool(buffer, tab, "insStart", _insStart);
	saveVector2I(buffer, tab, "ssEnd", _ssEnd);
	saveVector2I(buffer, tab, "seEnd", _seEnd);
	saveBool(buffer, tab, "sqEnd", _sqEnd);
	saveBool(buffer, tab, "insEnd", _insEnd);
	saveInt(buffer, tab, "operNumber", _operNumber);
}

bool HistoryEvent::loadFields(JSONData* data, LS2Array* classes)
{
	if (!HistoryEventArray::loadFields(data, classes)) return false;
	if (!loadVector2I(_ssStart, data, "ssStart")) return false;
	if (!loadVector2I(_seStart, data, "seStart")) return false;
	if (!loadBool(_sqStart, data, "sqStart")) return false;
	if (!loadBool(_insStart, data, "insStart")) return false;
	if (!loadVector2I(_ssEnd, data, "ssEnd")) return false;
	if (!loadVector2I(_seEnd, data, "seEnd")) return false;
	if (!loadBool(_sqEnd, data, "sqEnd")) return false;
	if (!loadBool(_insEnd, data, "insEnd")) return false;
	if (!loadInt(_operNumber, data, "operNumber")) return false;
	return true;
}

void History::copyFields(const void* x)
{
	HISTORYEVENTS::copyFields(x);
	const History* he = (History*)x;
	_operNumber = he->_operNumber;
}

void History::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	HISTORYEVENTS::saveFields(buffer, tab, classes);
	saveInt(buffer, tab, "operNumber", _operNumber);
}

bool History::loadFields(JSONData* data, LS2Array* classes)
{
	if (!HISTORYEVENTS::loadFields(data, classes)) return false;
	if (!loadInt(_operNumber, data, "operNumber")) return false;
	return true;
}

void Lines::fillPtr(ustring** ptr, int count) noexcept
{
	for (int i = 0; i < count; i++)
	{
		ustring* s = new ustring;
		tagLink(s);
		ptr[i] = s;
	}
}

Lines::Lines(const Lines* l)
{
	if (l)
	{
		for (int i = 0, c = l->count(); i < c; i++)
			add(l->at(i)->clone());
	}
}

ustring Lines::join(const ustring& d)
{
	if (_count == 0) return ustring();
	if (_count == 1) return ustring(*at(0));

	// Подсчет общего размера результата
	int total_length = 0;
	int d_len = d.count();

	for (int i = 0; i < _count; i++) total_length += at(i)->count();

	// Добавляем длину разделителей между строками
	total_length += d_len * (_count - 1);

	// Создаем строку с предварительным выделением памяти
	ustring res;
	res.length(total_length);

	Uint32* res_data = res.data();
	int pos = 0;

	// Копируем первую строку
	if (_count > 0)
	{
		ustring* first = at(0);
		int first_len = first->count();
		if (first_len > 0)
		{
			Uint32* first_data = first->data();
			memcpy(res_data, first_data, first_len * sizeof(Uint32));
			pos = first_len;
		}
	}

	// Копируем остальные строки с разделителями
	for (int i = 1; i < _count; i++)
	{
		// Копируем разделитель
		if (d_len > 0)
		{
			Uint32* d_data = d.data();
			memcpy(res_data + pos, d_data, d_len * sizeof(Uint32));
			pos += d_len;
		}

		// Копируем строку
		ustring* curr = at(i);
		int curr_len = curr->count();
		if (curr_len > 0)
		{
			Uint32* curr_data = curr->data();
			memcpy(res_data + pos, curr_data, curr_len * sizeof(Uint32));
			pos += curr_len;
		}
	}

	return res;
}

ustring* Lines::njoin(const ustring& d)
{
	if (_count == 0) return new ustring();

	// Подсчет общего размера результата
	int total_length = 0;
	int d_len = d.count();

	for (int i = 0; i < _count; i++) total_length += at(i)->count();

	// Добавляем длину разделителей между строками
	total_length += d_len * (_count - 1);

	// Создаем строку с предварительным выделением памяти
	ustring* res = new ustring();
	res->length(total_length);

	Uint32* res_data = res->data();
	int pos = 0;

	// Копируем первую строку
	if (_count > 0)
	{
		ustring* first = at(0);
		int first_len = first->count();
		if (first_len > 0)
		{
			Uint32* first_data = first->data();
			memcpy(res_data, first_data, first_len * sizeof(Uint32));
			pos = first_len;
		}
	}

	// Копируем остальные строки с разделителями
	for (int i = 1; i < _count; i++)
	{
		// Копируем разделитель
		if (d_len > 0)
		{
			Uint32* d_data = d.data();
			memcpy(res_data + pos, d_data, d_len * sizeof(Uint32));
			pos += d_len;
		}

		// Копируем строку
		ustring* curr = at(i);
		int curr_len = curr->count();
		if (curr_len > 0)
		{
			Uint32* curr_data = curr->data();
			memcpy(res_data + pos, curr_data, curr_len * sizeof(Uint32));
			pos += curr_len;
		}
	}

	return res;
}

void Lines::split(const ustring* s, const ustring& d)
{
	if (!s) return;

	int src_len = s->count();
	if (!src_len) return;

	Uint32* source = s->data();
	int d_len = d.count();
	Uint32* delim = d.data();

	// Если разделитель пустой, возвращаем исходную строку
	if (d_len == 0)
	{
		ustring* curr = new ustring;
		curr->insertInternal(0, source, src_len);
		int old_count = count();
		length(old_count + 1);
		_data[old_count] = curr;
		tagLink(curr);
		return;
	}

	int substring_count = 1;

	// Оптимизированный подсчет количества подстрок
	if (d_len == 1)
	{
		Uint32 delim_char = delim[0];
		for (int i = 0; i < src_len; i++) if (source[i] == delim_char) substring_count++;
	}
	else if (d_len == 2)
	{
		Uint32 delim_char1 = delim[0];
		Uint32 delim_char2 = delim[1];
		for (int i = 0; i <= src_len - 2; i++)
		{
			if (source[i] == delim_char1 && source[i + 1] == delim_char2)
			{
				substring_count++;
				i++; // Пропускаем второй символ
			}
		}
	}
	else if (d_len <= src_len)
	{
		for (int i = 0; i <= src_len - d_len; )
		{
			if (memcmp(source + i, delim, d_len * sizeof(Uint32)) == 0)
			{
				substring_count++;
				i += d_len;
			}
			else i++;
		}
	}

	int old_count = count();
	length(old_count + substring_count);

	int start = 0;
	int target_idx = old_count;
	ustring* curr;

	// Основной цикл с оптимизациями
	if (d_len == 1)
	{
		Uint32 delim_char = delim[0];
		for (int i = 0; i < src_len; i++)
		{
			if (source[i] == delim_char)
			{
				curr = new ustring;
				if (i - start > 0) curr->insertInternal(0, source + start, i - start);
				_data[target_idx] = curr;
				tagLink(curr);
				target_idx++;
				start = i + 1;
			}
		}
	}
	else if (d_len == 2)
	{
		Uint32 delim_char1 = delim[0];
		Uint32 delim_char2 = delim[1];
		for (int i = 0; i <= src_len - 2; i++)
		{
			if (source[i] == delim_char1 && source[i + 1] == delim_char2)
			{
				curr = new ustring;
				if (i - start > 0) curr->insertInternal(0, source + start, i - start);
				_data[target_idx] = curr;
				tagLink(curr);
				target_idx++;
				start = i + 2;
				i++; // Пропускаем второй символ
			}
		}
	}
	else if (d_len <= src_len)
	{
		for (int i = 0; i <= src_len - d_len; )
		{
			if (memcmp(source + i, delim, d_len * sizeof(Uint32)) == 0)
			{
				curr = new ustring;
				if (i - start > 0) curr->insertInternal(0, source + start, i - start);
				_data[target_idx] = curr;
				tagLink(curr);
				target_idx++;
				start = i + d_len;
				i += d_len;
			}
			else i++;
		}
	}

	// Последняя подстрока
	curr = new ustring;
	if (src_len - start > 0) curr->insertInternal(0, source + start, src_len - start);
	_data[target_idx] = curr;
	tagLink(curr);
}

bool Lines::contains(const ustring& s)
{
	if (!&s) return false;
	for (int i = 0; i < _count; i++) if (*at(i) == s) return true;
	return false;
}

static bool nblock(Vector2I& from, Vector2I& to, bool square)
{
	int a;
	bool res;
	if (square)
	{
		if (from.x > to.x)
		{
			a = from.x;
			from.x = to.x;
			to.x = a;
		}
		if (from.y > to.y)
		{
			a = from.y;
			from.y = to.y;
			to.y = a;
		}
		to.x--;
		res = to.y >= from.y && to.x >= from.x && from.y >= 0 && from.x >= 0;
	}
	else
	{
		if (from.y > to.y || from.y == to.y && from.x > to.x)
		{
			a = from.x;
			from.x = to.x;
			to.x = a;
			a = from.y;
			from.y = to.y;
			to.y = a;
		}
		to.x--;
		res = (to.y >= from.y || to.y == from.y && to.x >= from.x) && from.y >= 0 && from.x >= 0;
	}
	return res;
}

Vector2I Lines::blockRemove(Vector2I from, Vector2I to, bool square, bool newStr)
{
	if (!nblock(from, to, square)) return from;
	if (square || from.y == to.y)
	{
		int l = to.x - from.x + 1;
		for (int i = from.y, c = std::min(to.y, _count - 1); i <= c; i++)
		{
			ustring* s = _data[i];
			operNew(hoSet, i, s);
			s->remove(from.x, l);
			operAfter(s);
		}
	}
	else if (newStr)
	{
		ustring* ss;
		if (from.y < _count)
		{
			ss = _data[from.y];
			operNew(hoSet, from.y, ss);
			ss->remove(from.x, ss->count() - from.x);
			operAfter(ss);
		}
		else return from;
		int f = from.y + 1, t = to.y - 1;
		if (history()) for (int i = f, c = std::min(t, _count - 1); i <= c; i++, to.y--) operNew(hoDel, i, at(i));
		remove(f, t - f + 1);
		if (to.y < _count)
		{
			ustring* s = _data[to.y];
			if (to.x >= 0)
			{
				operNew(hoSet, to.y, s);
				s->remove(0, to.x + 1);
				operAfter(s);
			}

			operNew(hoSet, from.y, ss);
			ss->insert(ss->count(), s->data(), s->count());
			operAfter(ss);

			operNew(hoDel, to.y, s);
			remove(to.y, 1);
		}
	}
	return from;
}

ustring Lines::blockGet(Vector2I from, Vector2I to, bool square)
{
	if (!nblock(from, to, square)) return sEmpty;
	ustring res;
	if (square || from.y == to.y)
	{
		int l = to.x - from.x + 1;
		for (int i = from.y, c = std::min(to.y, _count - 1); i <= c; i++) 
			res += (res.count() ? sEOLn : sEmpty) + _data[i]->esubstr(from.x, l);
	}
	else
	{
		int i = from.y;
		ustring* s = i < _count ? _data[i] : &sEmpty;
		int l = s->count() - from.x;
		if (l < 0) l = 0;
		res += s->substr(from.x, l);
		for (i++; i <= to.y - 1; i++)
		{
			res += sEOLn;
			res += (i < _count ? *_data[i] : sEmpty);
		}
		res += sEOLn;
		ustring a = (to.y < _count ? _data[to.y] : &sEmpty)->substr(0, to.x + 1);
		res += a;
	}
	return res;
}

Vector2I Lines::blockSet(ustring text, Vector2I from, bool square, bool newStr)
{
	if (from.x < 0 || from.y < 0) return from;
	Vector2I res(from);
	Lines l;
	l.split(&text, sEOLn);
	int y = from.y + (l._count ? l._count - 1 : 0);
	ustring* s = nullptr;
	int c;
	if (square || l._count == 1)
	{
		int i = 0, j = from.y;
		if (newStr)
		{
			if (y >= _count)
			{
				for (int k = _count; k <= y; k++)
				{
					ustring* s = new ustring;
					insert(k, s);
					operNew(hoIns, k, s);
				}
			}
			c = l._count;
		}
		else c = std::min(l._count, _count - from.y);
		for (; i < c; i++, j++)
		{
			s = l._data[i];
			ustring* x = _data[j];
			operNew(hoSet, j, x);
			x->insert(from.x, s->data(), s->count());
			operAfter(x);
		}
		if (s)
		{
			res.x = from.x + s->count();
			res.y = j - 1;
		}
	}
	else if (newStr)
	{
		int i = 0, j = from.y;
		if (j >= _count)
		{
			for (int k = _count; k <= j; k++)
			{
				ustring* s = new ustring;
				insert(k, s);
				operNew(hoIns, k, s);
			}
		}
		ustring last;
		if (i < l._count)
		{
			s = _data[j];
			int c = s->count() - from.x;
			if (c < 0) c = 0;
			last += s->substr(from.x, c);
			operNew(hoSet, j, s);
			s->remove(from.x, c);
			ustring* x = l[i];
			s->insert(from.x, x->data(), x->count());
			operAfter(s);
			i++, j++;
		}
		for (; i < l._count; i++, j++)
		{
			s = l._data[i];
			insert(j, s);
			operNew(hoIns, j, s);
		}
		if (s)
		{
			res.x = s->count();
			res.y = y;
			operNew(hoSet, j - 1, s);
			s->insert(s->count(), last.data(), last.count());
			operAfter(s);
		}
	}
	return res;
}

void Lines::strJoin(Vector2I from, bool newStr)
{
	if (from.y < 0 || from.y >= _count || from.x < 0) return;
	ustring* s = _data[from.y];
	if (from.x < s->count())
	{
		operNew(hoSet, from.y, s);
		s->remove(from.x, 1);
		operAfter(s);
		return;
	}
	if (from.y < _count - 1 && newStr)
	{
		ustring* ins = _data[from.y + 1];
		operNew(hoSet, from.y, s);
		s->insert(from.x, ins->data(), ins->count());
		operAfter(s);
		operNew(hoDel, from.y + 1, at(from.y + 1));
		remove(from.y + 1, 1);
	}
}

Vector2I Lines::strSplit(Vector2I from)
{
	if (from.y < 0 || from.x < 0) return from;
	if (from.x == from.y && !from.x && !count())
	{
		ustring* x = new ustring;
		operNew(hoIns, from.y, x);
		insert(from.y + 1, x);
		return {0, 1};
	}
	Vector2I res(0, from.y + 1);
	if (from.y >= _count) return res;
	ustring* s = _data[from.y];
	if (from.x > s->count())
	{
		ustring* x = new ustring;
		operNew(hoIns, from.y + 1, x);
		insert(from.y + 1, x);
	}
	else
	{
		int l = s->count() - from.x;
		ustring* x = new ustring(*s, from.x, l);
		operNew(hoIns, from.y + 1, x);
		insert(from.y + 1, x);
		operNew(hoSet, from.y, s);
		s->remove(from.x, l);
		operAfter(s);
	}
	return res;
}

void Lines::strChar(Vector2I from, const ustring& str, bool insertMode, bool newStr)
{
	if (from.y < 0 || from.x < 0) return;
	if (!newStr && from.y >= count()) return;
	for(int i = _count; i <= from.y; i++)
	{
		ustring* x = new ustring;
		operNew(hoIns, i, x);
		insert(i, x);
	}
	ustring* s = _data[from.y];
	operNew(hoSet, from.y, s);
	int c = str.count();
	s->insert(from.x, str.data(), c);
	if (!insertMode) s->remove(from.x + c, c);
	operAfter(s);
}

void Lines::operBefore(ustring* str, int pos)
{
	HistoryOper* hOper = operCurr();
	if (!hOper) return;
	hOper->before(str ? new ustring(*str) : nullptr);
	if (pos >= 0) hOper->pos(pos);
}

void Lines::operAfter(ustring* str, int pos)
{
	HistoryOper* hOper = operCurr();
	if (!hOper) return;
	hOper->after(str ? new ustring(*str) : nullptr);
	if (pos >= 0) hOper->pos(pos);
}

void Lines::operBeforeAfter(ustring* stra, ustring* strb, int pos)
{
	HistoryOper* hOper = operCurr();
	if (!hOper) return;
	hOper->before(stra ? new ustring(*stra) : nullptr);
	hOper->after(strb ? new ustring(*strb) : nullptr);
	if (pos >= 0) hOper->pos(pos);
}

HistoryEvent* Lines::eventRestore(int dir)
{
	HistoryEvent* he = eventCurr();
	if (!he) return nullptr;
	if (dir >= 0)
	{
		for (int i = he->count() - 1; i >= 0; i--)
		{
			HistoryOper* oper = he->at(i);
			switch (oper->type())
			{
				case hoSet:
					at(oper->pos(), new ustring(*oper->before()));
					break;
				case hoIns:
					remove(oper->pos(), 1);
					break;
				case hoDel:
					insert(oper->pos(), new ustring(*oper->before()));
					break;
			}
		}
	}
	else
	{
		for (int i = 0, c = he->count(); i < c; i++)
		{
			HistoryOper* oper = he->at(i);
			switch (oper->type())
			{
				case hoSet:
					at(oper->pos(), new ustring(*oper->after()));
					break;
				case hoIns:
					insert(oper->pos(), new ustring(*oper->before()));
					break;
				case hoDel:
					remove(oper->pos(), 1);
					break;
			}
		}
	}
	return he;
}

bool Lines::histRestore(Vector2I& ss, Vector2I& se, bool& square, bool& insertMode, int dir)
{
	History* h = history();
	if (!h) return false;
	int pos = h->operNumber();
	if (dir >= 0)
	{
		if (pos <= 0) return false;
		h->operNumber(pos - 1);
		HistoryEvent* he = eventRestore(dir);
		if (he)
		{
			ss = he->ssStart();
			se = he->seStart();
			square = he->sqStart();
			insertMode = he->insStart();
		}
	}
	else
	{
		if (pos >= h->count()) return false;
		HistoryEvent* he = eventRestore(dir);
		if (he)
		{
			ss = he->ssEnd();
			se = he->seEnd();
			square = he->sqEnd();
			insertMode = he->insEnd();
		}
		h->operNumber(pos + 1);
	}
	return true;
}

HistoryEvent* Lines::eventStart(Vector2I ss, Vector2I se, bool square, bool insertMode)
{
	History* h = history();
	if (!h) return nullptr;
	int pos = h->operNumber();
	HistoryEvent* event = new HistoryEvent;
	event->ssStart(ss);
	event->seStart(se);
	event->sqStart(square);
	event->insStart(insertMode);
	h->insert(pos, event);
	if (h->count() > MAX_HISTORY_COUNT)
	{
		if (pos == 0) h->remove(h->count() - 1, 1);
		else h->remove(0, 1);
	}
	return event;
}

HistoryEvent* Lines::eventCancel()
{
	History* h = history();
	if (!h) return nullptr;
	int pos = h->operNumber();
	if (pos < h->count()) h->remove(pos);
	HistoryEvent* event = pos < h->count() ? h->at(pos) : nullptr;
	return event;
}

HistoryEvent* Lines::eventCurr()
{
	History* h = history();
	if (!h) return nullptr;
	int pos = h->operNumber();
	if (pos < 0 || pos >= h->count()) return nullptr;
	return h->at(pos);
}

HistoryEvent* Lines::eventEnd(Vector2I ss, Vector2I se, bool square, bool insertMode)
{
	HistoryEvent* event = eventCurr();
	if (!event) return nullptr;
	if (!event->count() && event->ssStart() == ss && event->seStart() == se && 
		event->sqStart() == square && event->insStart() == insertMode)
	{
		history()->remove(-1, -1);
		return nullptr;
	}
	event->ssEnd(ss);
	event->seEnd(se);
	event->sqEnd(square);
	event->insEnd(insertMode);
	history()->operNumber(history()->operNumber() + 1);
	return event;
}

HistoryOper* Lines::operNew(HOType type, int pos, ustring* stra, ustring* strb)
{
	HistoryEvent* event = eventCurr();
	if (!event) return nullptr;
	HistoryOper* oper = new HistoryOper;
	oper->type(type);
	if (pos >= 0) oper->pos(pos);
	if (stra) oper->before(new ustring(*stra));
	if (strb) oper->after(new ustring(*strb));
	event->add(oper);
	return oper;
}

HistoryOper* Lines::operCurr()
{
	HistoryEvent* event = eventCurr();
	if (!event) return nullptr;
	int c = event->count();
	HistoryOper* oper = c ? event->at(c - 1) : nullptr;
	return oper;
}

bool Lines::operDelete()
{
	HistoryEvent* event = eventCurr();
	if (!event) return false;
	int c = event->count();
	return event->remove(-1, 1);
}

History* Lines::histStart()
{
	History* h = new History;
	history(h);
	return h;
}

void Lines::histClear()
{
	History* h = history();
	if (!h) return;
	tagFree(h);
	history(nullptr);
}

void Lines::copyFields(const void* x)
{
	TextLines::copyFields(x);
	const Lines* l = (Lines*)x;
	history(l->_history ? l->_history->clone() : nullptr);
}

void Lines::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	TextLines::saveFields(buffer, tab, classes);
	saveClass<History*>(buffer, tab, "history", _history, classes);
}

bool Lines::loadFields(JSONData* data, LS2Array* classes)
{
	if (!TextLines::loadFields(data, classes)) return false;
	History* h;
	if (!loadClass<History*>(h, data, "history", classes)) return false;
	history(h);
	return true;
}

std::wstring utf8ToWide(const std::string& utf8)
{
	int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, NULL, 0);
	std::wstring wide(size, 0);
	MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &wide[0], size);
	return wide;
}

void replaceTab(ustring* ustr)
{
	Uint32* dt = sTab.data(), ct = sTab.count(), cc = ct - 1;
	for (int i = 0; i < ustr->count(); i++)
		if (ustr->at(i) == chTab)
		{
			ustr->remove(i);
			ustr->insert(i, dt, ct);
			i += cc;
		}
}
void replaceTab(ustring& ustr) { replaceTab(&ustr); }

//bool isDir(const ustring& path)
//{
//	if (path == "") return true;
//	std::filesystem::path dir = utf8ToWide(path.utf8());
//	return std::filesystem::is_directory(dir);
//}

void setDir(const ustring& path)
{
	if (path == "") return;
	std::filesystem::path dir = utf8ToWide(path.utf8());
	try
	{
		std::filesystem::current_path(dir);
	}
	catch(...)
	{
	}
}

ustring getDir()
{
	std::filesystem::path dir = std::filesystem::current_path();
	ustring res((const char*)dir.u8string().c_str());
	int c = res.count();
	Uint32 cc = res.at(c - 1);
	if (c > 0 && cc != '\\') res += '\\';
	return res;
}


void getReadyDrives(Lines& readyDrives)
{
	// 1. Получаем битовую маску существующих букв
	DWORD drivesMask = GetLogicalDrives();
	if (drivesMask == 0) return;

	// 2. Проходим по всем буквам A-Z
	for (int i = 0; i < 26; ++i) 
	{
		if (drivesMask & (1 << i)) 
		{
			char driveLetter = 'A' + i;
			std::string rootPath = std::string(1, driveLetter) + ":\\";

			// 3. Пытаемся получить метку тома (или любую другую информацию)
			//    Это безопасная проверка, которая провалится, если носитель не готов
			char volumeName[MAX_PATH];
			DWORD serialNumber;
			DWORD maxComponentLen;
			DWORD fileSystemFlags;
			char fileSystemName[MAX_PATH];

			BOOL isReady = GetVolumeInformationA(
				rootPath.c_str(),
				volumeName, sizeof(volumeName),
				&serialNumber,
				&maxComponentLen,
				&fileSystemFlags,
				fileSystemName, sizeof(fileSystemName)
			);

			// Если GetVolumeInformation успешен (вернул НЕ ноль), диск готов к работе
			if (isReady) 
			{
				ustring* letter = new ustring;
				*letter += (Uint32)driveLetter;
				readyDrives.add(letter);
			}
		}
	}
}

ustring getLastPartWithExtension(const ustring& fullPath) 
{
	std::string path = fullPath.utf8();
	while (!path.empty() && path.back() == '\\') path.pop_back();
	if (path.empty()) return ustring();
	std::filesystem::path p(utf8ToWide(path));
	std::filesystem::path last = p.filename();
	if (last.string() == "\\") return ustring();
	return ustring((const char*)last.u8string().c_str());
}

bool isSystem(const ustring& path)
{
	std::wstring wpath = utf8ToWide(path.utf8());
	DWORD attributes = GetFileAttributesW(wpath.c_str());
	return (attributes != INVALID_FILE_ATTRIBUTES) && 
		(attributes & FILE_ATTRIBUTE_SYSTEM) != 0;
}

bool isHidden(const ustring& path)
{
	std::wstring wpath = utf8ToWide(path.utf8());
	DWORD attributes = GetFileAttributesW(wpath.c_str());
	return (attributes != INVALID_FILE_ATTRIBUTES) &&
		(attributes & FILE_ATTRIBUTE_HIDDEN);
}

bool isReadOnly(const ustring& path)
{
	std::wstring wpath = utf8ToWide(path.utf8());
	DWORD attributes = GetFileAttributesW(wpath.c_str());
	return (attributes != INVALID_FILE_ATTRIBUTES) &&
		(attributes & FILE_ATTRIBUTE_READONLY);
}

bool isDir(const ustring& path)
{
	std::wstring wpath = utf8ToWide(path.utf8());
	DWORD attributes = GetFileAttributesW(wpath.c_str());
	return (attributes != INVALID_FILE_ATTRIBUTES) &&
		(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

bool addFilesFromDirectory(const ustring& dirName, Lines& l)
{
	if (dirName == "*")
	{
		getReadyDrives(l);
		return true;
	}

	std::string utf8Path = dirName.utf8();

	// Убираем завершающий слеш
	while (!utf8Path.empty() && (utf8Path.back() == '\\' || utf8Path.back() == '/') && utf8Path.length() > 3)
	{
		utf8Path.pop_back();
	}

	// Конвертируем в wide для проверки и поиска
	int wideSize = MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, NULL, 0);
	if (wideSize == 0) return false;

	std::wstring widePath(wideSize, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, &widePath[0], wideSize);
	widePath.pop_back();

	// Проверка 1: существует ли путь?
	struct _stat64i32 statInfo;
	if (_wstat(widePath.c_str(), &statInfo) != 0) 
	{
		return false; // Путь не существует
	}

	// Проверка 2: является ли это каталогом?
	if (!(statInfo.st_mode & _S_IFDIR)) 
	{
		return false; // Это не каталог
	}

	// Поиск файлов
	std::wstring searchMask = widePath + L"\\*.*";

	struct _wfinddata_t fileInfo;
	intptr_t handle = _wfindfirst(searchMask.c_str(), &fileInfo);

	if (handle == -1) 
	{
		return false; // Не удалось открыть каталог
	}

	do 
	{
		if (wcscmp(fileInfo.name, L".") != 0 && wcscmp(fileInfo.name, L"..") != 0) 
		{
			std::wstring fullPathW = //widePath + L"\\" + 
				fileInfo.name;

			// Конвертируем обратно в UTF-8
			int utf8Size = WideCharToMultiByte(CP_UTF8, 0, fullPathW.c_str(), -1, NULL, 0, NULL, NULL);
			if (utf8Size > 0) 
			{
				std::string fullPath(utf8Size, '\0');
				WideCharToMultiByte(CP_UTF8, 0, fullPathW.c_str(), -1, &fullPath[0], utf8Size, NULL, NULL);
				fullPath.pop_back();

				l.add(new ustring(fullPath));
			}
		}
	} 
	while (_wfindnext(handle, &fileInfo) == 0);

	_findclose(handle);
	return true; // Успех (даже если каталог пустой)
}

ustring fileRename(const ustring& src, const ustring& dst, bool replaceSpecial = false)
{
	if (src == dst) return src;

	ustring target = dst;

	if (!target.count()) target = " ";

	std::filesystem::path old_path(utf8ToWide(src.utf8()));
	std::filesystem::path new_path(utf8ToWide(target.utf8()));

	// Дополнительная проверка на некорректные символы в имени
	// (Windows: : * ? " < > |)
	if (dst.utf8().find_first_of(":*?\"<>|") != std::string::npos) {
		if (replaceSpecial)
		{
			target = replaceAll(target, "\"", "″");
			target = replaceAll(target, ":", "ː");
			target = replaceAll(target, "*", "∗");
			target = replaceAll(target, "?", "ʔ");
			target = replaceAll(target, "<", "‹");
			target = replaceAll(target, ">", "›");
			target = replaceAll(target, "|", "∣");
			new_path = utf8ToWide(target.utf8());
		}
		else throw std::runtime_error(
			"Uncorrect name \"" + dst.utf8() +
			"\": contains prohibited Windows characters (: * ? < > | quotes)"
		);
	}

	// Проверяем существование исходного объекта
	std::error_code ec;
	if (!std::filesystem::exists(old_path, ec)) {
		if (ec) {
			throw std::runtime_error(
				"It's impossible to verify the existence of \"" + src.utf8() +
				"\": " + ec.message()
			);
		}
		else {
			throw std::runtime_error(
				"Object \"" + src.utf8() + "\" is not exists"
			);
		}
	}

	// Проверяем существование целевого объекта
	if (std::filesystem::exists(new_path, ec)) {
		throw std::runtime_error(
			"Target object \"" + dst.utf8() + "\" already exists"
		);
	}

	// Выполняем переименование (работает и для файлов, и для каталогов)
	std::filesystem::rename(old_path, new_path, ec);

	if (ec) {
		// Анализируем конкретную ошибку
		if (ec == std::errc::permission_denied) {
			throw std::runtime_error(
				"Access denied to \"" + src.utf8() +
				"\": check the read/write permissions"
			);
		}
		else if (ec == std::errc::invalid_argument) {
			throw std::runtime_error(
				"Uncorrect path: \"" + src.utf8() + "\" -> \"" + dst.utf8() + "\""
			);
		}
		else if (ec == std::errc::no_such_file_or_directory) {
			throw std::runtime_error(
				"Object \"" + src.utf8() + "\" is not find"
			);
		}
		else if (ec == std::errc::file_exists) {
			throw std::runtime_error(
				"Target object \"" + dst.utf8() + "\" is already exists"
			);
		}
		else if (ec == std::errc::cross_device_link) {
			throw std::runtime_error(
				"Can't rename: the source and target objects are located in different places"
			);
		}
		else {
			throw std::runtime_error(
				"Renaming error \"" + src.utf8() + "\" to \"" + dst.utf8() + "\": " + ec.message()
			);
		}
	}
	return target;
}

ustring getRootPath()
{
	wchar_t buffer[65536];
	GetModuleFileNameW(NULL, buffer, 65536);
	std::filesystem::path dir = std::filesystem::path(buffer).parent_path();
	ustring res((const char*)dir.u8string().c_str());
	int c = res.count();
	Uint32 cc = res.at(c - 1);
	if (c > 0 && cc != '\\') res += '\\';
	return res;
}

ustring rootPath = getRootPath();

bool Lines::loadFromFile(const ustring& path, bool clear, bool repltab)
{
	if (clear) this->clear();

	if (addFilesFromDirectory(path, *this)) return true;

	std::filesystem::path pathType = utf8ToWide(path.utf8());

	try
	{
		std::ifstream file(pathType);
		if (!file.is_open()) return false;
		char bom[3] = {};
		if (file.read(bom, 3) &&
			static_cast<unsigned char>(bom[0]) == 0xEF &&
			static_cast<unsigned char>(bom[1]) == 0xBB &&
			static_cast<unsigned char>(bom[2]) == 0xBF)
		{
			// BOM обнаружен, файл начинается с 4-го байта
		}
		else
		{
			// BOM не обнаружен, возвращаемся к началу
			file.seekg(0);
		}
		string8 stdLine;
		while (std::getline(file, stdLine))
		{
			if (!stdLine.empty() && stdLine.back() == '\r')	stdLine.pop_back();
			ustring* ustr = new ustring(stdLine);
			if (repltab) replaceTab(ustr);
			add(ustr);
		}
	}
	catch (const std::filesystem::filesystem_error&)
	{
		return false;
	}
	return true;
}

void replaceSpacesToTabs(ustring* line)
{
	int ls = 0, i = 0, tc = sTab.count();
	for (int c = line->count(); i < c; i++)
	{
		Uint32 ch = line->at(i);
		if (ch == chTab) ls += tc;
		else if (ch <= chSpace) ls++;
		else break;
	}
	if (ls >= tc)
	{
		line->remove(0, i);
		int c = ls / tc, m = ls % tc;
		line->insert(0, sTab * c + sSpace * m);
	}
}

void replaceSpacesToTabs(ustring& line) { replaceSpacesToTabs(&line); }

bool Lines::saveToFile(const ustring& path, bool windowsNewLine, bool useBOM, bool repltab) const
{
	std::filesystem::path pathType = utf8ToWide(path.utf8());
	std::ofstream file(pathType, std::ios::binary);
	if (!file.is_open()) return false;
	if (useBOM) file.write("\xEF\xBB\xBF", 3);
	const char* eol = windowsNewLine ? "\r\n" : "\n";
	size_t eolSize = windowsNewLine ? 2 : 1;
	int tc = sTab.count();
	for (int i = 0, totalCount = count(); i < totalCount; i++)
	{
		if (ustring* line = at(i))
		{
			if (repltab) replaceSpacesToTabs(line);
			const std::string& utf8Str = line->utf8();
			file.write(utf8Str.data(), utf8Str.size());
			if (i != totalCount - 1) file.write(eol, eolSize);
		}
	}
	return file.good();
}

//-----------------------------------------------------------------------------------

void tagLink(const void* tag) { if (tag) ((Linked*)tag)->addLink(); }
void tagClear(void* tag) { if (tag) { ((Linked*)*(void**)tag)->free(); *(void**)tag = nullptr; } }
void tagFree(const void* tag) { if (tag) ((Linked*)tag)->free(); }
void tagSet(void* dst, void* src)
{
	tagLink(src);
	tagFree(*(void**)dst);
	*(void**)dst = src;
}

//--------------------------------------------------------------------------------------

static ustring readFromFile(const ustring& path)
{
	std::filesystem::path pathType = utf8ToWide(path.utf8());
	std::ifstream file(pathType, std::ios::binary);

	if (!file.bad())
	{
		bool wasBOM = false;
		char bom[3];
		if (file.read(bom, 3) &&
			static_cast<unsigned char>(bom[0]) == 0xEF &&
			static_cast<unsigned char>(bom[1]) == 0xBB &&
			static_cast<unsigned char>(bom[2]) == 0xBF)
		{
			// BOM обнаружен, файл начинается с 4-го байта
		}
		else
		{
			// BOM не обнаружен, возвращаемся к началу
			file.seekg(0);
			bool wasBOM = true;
		}
		auto size = std::filesystem::file_size(pathType) - (wasBOM ? 3 : 0);
		string8 content;
		content.resize(size);
		file.read(content.data(), size);
		ustring result(content);
		return result;
	}
	return "";
}

static ustring* nreadFromFile(const ustring& path)
{
	std::filesystem::path pathType = utf8ToWide(path.utf8());
	if (!std::filesystem::exists(pathType)) return new ustring;
	std::ifstream file(pathType, std::ios::binary);
	if (!file.bad())
	{
		char bom[3];
		bool wasBOM = false;
		if (file.read(bom, 3) &&
			static_cast<unsigned char>(bom[0]) == 0xEF &&
			static_cast<unsigned char>(bom[1]) == 0xBB &&
			static_cast<unsigned char>(bom[2]) == 0xBF)
		{
			// BOM обнаружен, файл начинается с 4-го байта
		}
		else
		{
			// BOM не обнаружен, возвращаемся к началу
			file.seekg(0);
			bool wasBOM = true;
		}
		auto size = std::filesystem::file_size(pathType) - (wasBOM ? 3 : 0);
		string8 content;
		content.resize(size);
		file.read(content.data(), size);
		ustring* result = new ustring;
		result->init(content);
		return result;
	}
	return new ustring;
}

//--------------------------------------------------------------------------------------

static bool saveToFile(const ustring& path, const ustring& buffer, bool useBOM = false)
{
	std::filesystem::path pathType = utf8ToWide(path.utf8());
	std::ofstream file(pathType, std::ios::binary);
	if (!file.bad())
	{
		if (useBOM) file.write("\xEF\xBB\xBF", 3);
		string8* text = buffer.nutf8();
		file.write(text->data(), text->size());
		file.close();
		tagFree(text);
		return true;
	}
	return false;
}

void saveBool(ustring& buffer, int tab, const char* name, bool value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += (name ? ustring("\"") + name + "\": " : ustring()) + (value ? "true" : "false") + ",";
}

void saveInt(ustring& buffer, int tab, const char* name, int value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += (name ? ustring("\"") + name + "\": " : ustring()) + numberFormat((double)value, 10, false, 0) + ",";
}

void saveUInt(ustring& buffer, int tab, const char* name, Uint32 value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += (name ? ustring("\"") + name + "\": " : ustring()) + numberFormat((double)value, 10, false, 0) + ",";
}

void savePointer(ustring& buffer, int tab, const char* name, void* value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	if (value)
	{
		uint64_t ptr_value = uint64_t(value);
		char ptr_buffer[20];
		snprintf(ptr_buffer, sizeof(ptr_buffer), "0x%" PRIx64, ptr_value);
		buffer += name ? ustring("\"") + name + "\": \"" + ptr_buffer + "\"," : ustring("\"") + ptr_buffer + "\",";
	}
	else buffer += name ? ustring("\"") + name + "\": null," : "null,";
}

void* getPointer(const ustring* s)
{
	uint64_t restored_value;
	sscanf_s(s->utf8().c_str(), "0x%" SCNx64, &restored_value);
	return (Linked*)restored_value;
}

void saveDouble(ustring& buffer, int tab, const char* name, double value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += (name ? ustring("\"") + name + "\": " : ustring()) + numberFormat(value) + ",";
}

void saveFloat(ustring& buffer, int tab, const char* name, float value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += (name ? ustring("\"") + name + "\": " : ustring()) + numberFormat(value) + ",";
}

void saveString(ustring& buffer, int tab, const char* name, const ustring& value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += (name ? ustring("\"") + name + "\": " : ustring()) + (&value ? value.toJSON() : "null") + ",";
}

void saveSB(ustring& buffer, int tab)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += "{";
}

void saveSE(ustring& buffer, int tab)
{
	if (buffer.count() && buffer.at(buffer.count() - 1) == ',') buffer.remove(buffer.count() - 1, 1);
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += "}";
}

void saveAB(ustring& buffer, int tab)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += "[";
}

void saveAE(ustring& buffer, int tab)
{
	if (buffer.count() && buffer.at(buffer.count() - 1) == ',') buffer.remove(buffer.count() - 1, 1);
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	buffer += "]";
}

void saveRGB(ustring& buffer, int tab, const char* name, const RGBAColor& value)
{
	saveUInt(buffer, tab, name, (int)(RGBAColor&)value);
}

void saveUIntArray(ustring& buffer, int tab, Uint32* array, int count, const char* name)
{
	if (buffer.count()) buffer += sEOLn;
	ustring tab_0 = sTab * tab;
	buffer += tab_0;
	if (name) buffer += ustring("\"") + name + "\":";
	saveAB(buffer, tab);
	ustring tab_1 = tab_0 + sTab;
	for (int i = 0; i < count; i++)	buffer += sEOLn + tab_1 + numberFormat((double)array[i], 10, false, 0) + ",";
	saveAE(buffer, tab);
	buffer += ",";
}

void saveUCharArray(ustring& buffer, int tab, unsigned char* array, int count, const char* name)
{
	if (buffer.count()) buffer += sEOLn;
	ustring tab_0 = sTab * tab;
	buffer += tab_0;
	if (name) buffer += ustring("\"") + name + "\":";
	saveAB(buffer, tab);
	ustring tab_1 = tab_0 + sTab;
	for (int i = 0; i < count; i++)	buffer += sEOLn + tab_1 + numberFormat((double)array[i], 10, false, 0) + ",";
	saveAE(buffer, tab);
	buffer += ",";
}

void saveVector2F(ustring& buffer, int tab, const char* name, const Vector2F& value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	if (name) buffer += ustring("\"") + name + "\":";
	saveSB(buffer, tab);
	saveDouble(buffer, tab + 1, "x", value.x);
	saveDouble(buffer, tab + 1, "y", value.y);
	saveSE(buffer, tab);
	buffer += ",";
}

void saveVector2I(ustring& buffer, int tab, const char* name, const Vector2I& value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	if (name) buffer += ustring("\"") + name + "\":";
	saveSB(buffer, tab);
	saveInt(buffer, tab + 1, "x", value.x);
	saveInt(buffer, tab + 1, "y", value.y);
	saveSE(buffer, tab);
	buffer += ",";
}

void saveRectF(ustring& buffer, int tab, const char* name, const RectF& value)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab;
	if (name) buffer += ustring("\"") + name + "\":";
	saveSB(buffer, tab);
	saveDouble(buffer, tab + 1, "x0", value.x0);
	saveDouble(buffer, tab + 1, "y0", value.y0);
	saveDouble(buffer, tab + 1, "x1", value.x1);
	saveDouble(buffer, tab + 1, "y1", value.y1);
	saveSE(buffer, tab);
	buffer += ",";
}

template<class T> void saveClassToFile(const ustring& path, const T& value)
{
	ustring buffer;
	saveClass<T>(buffer, 0, nullptr, value, nullptr);
	saveToFile(path, buffer);
}

void saveLinkedToFile(const ustring& path, const Linked*& value)
{
	saveClassToFile<Linked>(path, value);
}


bool loadBool(bool& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tBool) return false;
	obj = fObj->value.boolean;
	return true;
}

bool loadInt(int& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tDouble) return false;
	obj = (int)(fObj->value.number + (fObj->value.number >= 0 ? 0.1 : -0.1));
	return true;
}

bool loadUInt(Uint32& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tDouble) return false;
	obj = (int)(fObj->value.number + (fObj->value.number >= 0 ? 0.1 : -0.1));
	return true;
}

bool loadPointer(void*& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tString && fObj->value.type != tNull) return false;
	if (fObj->value.type == tString) obj = getPointer(fObj->value.str); else obj = nullptr;
	return true;
}

bool loadString(ustring& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tString && fObj->value.type != tNull) return false;
	if (fObj->value.type == tString) obj = *(fObj->value.str); else obj = "";
	return true;
}

bool loadDouble(double& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tDouble) return false;
	obj = fObj->value.number;
	return true;
}

bool loadFloat(float& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tDouble) return false;
	obj = (float)fObj->value.number;
	return true;
}

bool loadRGB(RGBAColor& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tDouble) return false;
	obj.init((Uint32)(fObj->value.number + (fObj->value.number >= 0 ? 0.1 : -0.1)));
	return true;
}

bool loadString(ustring*& obj, JSONData* data, const char* name, LS2Array* classes, bool mayBeNull, bool link)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type == tNull)
	{
		if (!mayBeNull) return false;
		if (link) tagSet(&obj, nullptr); else obj = nullptr;
		return true;
	}
	if (fObj->value.type != tString) return false;
	if (link) tagSet(&obj, fObj->value.str); else obj = fObj->value.str;
	return true;
}

bool loadStringIn(ustring* obj, JSONData* data, const char* name, LS2Array* classes)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tString) return false;
	*obj = *fObj->value.str;
	return true;
}

bool loadRectF(RectF& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tStruc) return false;
	if (!loadFloat(obj.x0, fObj->value.struc, "x0")) return false;
	if (!loadFloat(obj.x1, fObj->value.struc, "x1")) return false;
	if (!loadFloat(obj.y0, fObj->value.struc, "y0")) return false;
	if (!loadFloat(obj.y1, fObj->value.struc, "y1")) return false;
	return true;
}

bool loadVector2F(Vector2F& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tStruc) return false;
	if (!loadFloat(obj.x, fObj->value.struc, "x")) return false;
	if (!loadFloat(obj.y, fObj->value.struc, "y")) return false;
	return true;
}

bool loadVector2I(Vector2I& obj, JSONData* data, const char* name)
{
	JSONField* fObj = data->at(name);
	if (!fObj) return false;
	if (fObj->value.type != tStruc) return false;
	if (!loadInt(obj.x, fObj->value.struc, "x")) return false;
	if (!loadInt(obj.y, fObj->value.struc, "y")) return false;
	return true;
}

bool loadUIntArray(Uint32* array, JSONData* data, int count, const char* name)
{
	JSONField* fA = data->at("data");
	if (fA->value.type != tArray || fA->value.count != count) return false;
	JSONValue* vA = fA->value.array;
	for (int i = 0; i < count; i++)
	{
		JSONValue* v = vA + i;
		if (v->type != tDouble) return false;
		array[i] = (Uint32)(vA[i].number + 0.1);
	}
	return true;
}

bool loadUCharArray(unsigned char* array, JSONData* data, int count, const char* name)
{
	JSONField* fA = data->at("data");
	if (fA->value.type != tArray || fA->value.count != count) return false;
	JSONValue* vA = fA->value.array;
	for (int i = 0; i < count; i++)
	{
		JSONValue* v = vA + i;
		if (v->type != tDouble) return false;
		array[i] = (unsigned char)(vA[i].number + 0.1);
	}
	return true;
}

template<class T> bool loadClass(T& obj, ustring* buffer)
{
	JSONResult res = parseJSON(buffer);
	JSONData* data = res.data();
	if (!data || !data->fields || !data->fieldCount || data->errorMsg) return false;

	LS2Array* classes = new LS2Array;
	JSONValue value;
	memset(&value, 0, sizeof(value));
	value.type = tStruc;
	value.struc = data;

	return loadClass<T>(obj, &value, classes);
}

template<class T> bool loadClassFromFile(T& res, const ustring& path)
{
	ustring* buffer = nreadFromFile(path);
	bool r = loadClass<T>(res, buffer);
	return r;
}

Linked* loadLinkedFromFile(const ustring& path)
{
	Linked* obj = nullptr;
	loadClassFromFile<Linked*>(obj, path);
	return obj;
}

//--------------------------------------------------------------------------------------

void saveData(Data& buffer, void* value, int size)
{
	buffer.insert(buffer.count(), (char*)value, size);
}

bool loadData(void* value, Data& buffer, int size, int& pos)
{
	if (buffer.getdata(buffer.count(), (char*)value, size) != size) return false;
	pos += size;
	return true;
}

template<class T> void saveClass(ustring& buffer, int tab, const char* name, const T& value, LSArray* classes)
{
	if constexpr (std::is_pointer_v<T> && std::is_class_v<std::remove_pointer_t<T>>)
	{
		if (value)
		{
			bool createClasses = !classes;
			if (createClasses) classes = new LSArray;
			if (classes->find(value) >= 0)
			{
				savePointer(buffer, tab, name, value);
			}
			else
			{
				if (name)
				{
					if (buffer.count()) buffer += sEOLn;
					buffer += sTab * tab;
					buffer += ustring("\"") + name + "\":";
				}
				saveSB(buffer, tab);
				classes->add(value);
				int id = value->classId();
				saveInt(buffer, tab + 1, "#id", id);
				savePointer(buffer, tab + 1, "#ptr", value);
				if constexpr (HasLoadSaveFieldsPtr<T>) value->saveFields(buffer, tab + 1, classes);
				else
				{
					Data d;
					d.insert(0, (char*)value, (int)sizeof(std::remove_pointer_t<T>));
					buffer += sEOLn + sTab * (tab + 1) + "\"#body\":";
					saveAB(buffer, tab + 1);
					d.saveFields(buffer, tab + 2, classes);
					saveAE(buffer, tab + 1);
					buffer += ",";
				}
				saveSE(buffer, tab);
				buffer += ",";
			}
			if (createClasses) delete classes;
		}
		else
		{
			if (buffer.count()) buffer += sEOLn;
			buffer += sTab * tab;
			if (name) buffer += ustring("\"") + name + "\": ";
			buffer += "null,";
		}
	}
	else if constexpr (std::is_class_v<T>)
	{
		if (name)
		{
			if (buffer.count()) buffer += sEOLn;
			buffer += sTab * tab;
			buffer += ustring("\"") + name + "\":";
		}
		saveSB(buffer, tab);
		if constexpr (HasLoadSaveFields<T>) value.saveFields(buffer, tab + 1, classes);
		else
		{
			Data d;
			d.insert(0, (char*)&value, (int)sizeof(T));
			buffer += sEOLn + sTab * tab + "\"#body\":";
			saveAB(buffer, tab);
			d.saveFields(buffer, tab + 1, classes);
			saveAE(buffer, tab);
			buffer += ",";
		}
		saveSE(buffer, tab);
		buffer += ",";
	}
	else
	{
		if (name)
		{
			if (buffer.count()) buffer += sEOLn;
			buffer += sTab * tab;
			buffer += ustring("\"") + name + "\":";
		}
		saveSB(buffer, tab);
		Data d;
		d.insert(0, (char*)&value, (int)sizeof(T));
		d.saveFields(buffer, tab + 1, classes);
		saveSE(buffer, tab);
	}
}

template<class T> void savePtr(ustring& buffer, int tab, void* ptr, int count, LSArray* classes, ustring name)
{
	if (buffer.count()) buffer += sEOLn;
	buffer += sTab * tab + "\"" + name + "\":";
	if constexpr ((std::is_pointer_v<T> && !std::is_class_v<std::remove_pointer_t<T>>) || (!std::is_pointer_v<T> && !HasLoadSaveFields<T>))
	{
		saveSB(buffer, tab);
		Data d;
		d.insert(0, (char*)ptr, (int)sizeof(T) * count);
		d.saveFields(buffer, tab + 1, classes);
		saveSE(buffer, tab);
	}
	else
	{
		saveAB(buffer, tab);
		for (int i = 0; i < count; i++) saveClass<T>(buffer, tab + 1, nullptr, ((T*)ptr)[i], classes);
		saveAE(buffer, tab);
	}
	buffer += ",";
}

template<class T> bool deletePtr(void* ptr, int c)
{
	if constexpr (std::is_pointer_v<T> && std::is_class_v<std::remove_pointer_t<T>>)
	{
		for (int i = 0; i < c; i++)
			if constexpr (!IsLinked<T>)	delete ((T*)ptr)[i];
			else if (!((T*)ptr)[i]->links()) delete ((T*)ptr)[i];
	}
	return false;
}

template<class T> bool loadClass(T& value, JSONValue* fObj, LS2Array* classes)
{
	if (!fObj) return false;
	if constexpr (std::is_pointer_v<T> && std::is_class_v<std::remove_pointer_t<T>>)
	{
		if (fObj->type == tNull)
		{
			value = nullptr;
			return true;
		}
		if (fObj->type == tStruc)
		{
			JSONData* data = fObj->struc;

			JSONField* fId = data->at("#id");
			if (!fId || fId->value.type != tDouble) return false;
			int id = (int)(fId->value.number + 0.1);
			if (id < 0 || id >= classArray.count()) return false;

			JSONField* fPtr = data->at("#ptr");
			if (!fPtr || fPtr->value.type != tString || !fPtr->value.str) return false;
			void* cptr = getPointer(fPtr->value.str);

			ClassInfo& ci = classArray.at(id);
			T obj = (T)ci.classCreate()();

			classes->add(Key2L(cptr, obj));

			if constexpr (HasLoadSaveFieldsPtr<T>)
			{
				if (!obj->loadFields(data, classes))
				{
					delete obj;
					return false;
				}
				value = obj;
				return true;
			}
			fPtr = data->at("#body");
			if (fPtr->value.type != tStruc) return false;
			Data d;
			if (!d.loadFields(fPtr->value.struc, classes))
			{
				delete obj;
				return false;
			}
			d.getdata(0, (char*)obj, d.count());
			value = obj;
			return true;
		}
		if (fObj->type == tString)
		{
			static Key2L key;
			void* ptr = getPointer(fObj->str);
			key.sp(ptr);
			int idx = classes->find(key);
			if (idx < 0) return false;
			value = (T)classes->at(idx).mp();
			return true;
		}
		return false;
	}
	if constexpr (std::is_class_v<T>)
	{
		if (fObj->type != tStruc) return false;
		JSONData* data = fObj->struc;
		if constexpr (HasLoadSaveFields<T>)
		{
			if(!value.loadFields(fObj->struc, classes)) return false;
			return true;
		}
		JSONField* fBody = data->at("#body");
		if (!fBody || fBody->value.type != tStruc) return false;
		Data d;
		if (!d.loadFields(fBody->value.struc, classes)) return false;
		d.getdata(0, (char*)&value, d.count());
		return true;
	}
	if (fObj->type != tStruc) return false;
	Data d;
	if (!d.loadFields(fObj->struc, classes)) return false;
	d.getdata(0, (char*)&value, d.count());
	return true;
}

template<class T> bool loadClass(T& value, JSONData* data, const char* name, LS2Array* classes)
{
	JSONField* fData = data->at(name);
	if (!fData) return false;
	return loadClass<T>(value, &(fData->value), classes);
}

template<class T> bool loadPtr(void* ptr, int count, JSONData* data, const char* name, LS2Array* classes)
{
	JSONField* fData = data->at(name);
	if constexpr ((std::is_pointer_v<T> && !std::is_class_v<std::remove_pointer_t<T>>) || (!std::is_pointer_v<T> && !HasLoadSaveFields<T>))
	{
		if (!fData || fData->value.type != tStruc) return false;
		Data d;
		if (!d.loadFields(fData->value.struc, classes)) return false;
		d.getdata(0, (char*)ptr, d.count());
		return true;
	}
	if (!fData || fData->value.type != tArray || count != fData->value.count) return false;
	for (int i = 0; i < count; i++) if (!loadClass<T>(((T*)ptr)[i], &(fData->value.array[i]), classes)) return deletePtr<T>(ptr, i);
	return true;
}

ustring* getStrByName(JSONData* data, const char* name) 
{ 
	JSONField* f = data->at("data");
	if (!f || f->value.type != tString) return nullptr;
	return f->value.str; 
}

void trimRam() {
	HANDLE hProcess = GetCurrentProcess();

	// -1 означает "уменьшить до минимально возможного"
	// QUOTA_LIMITS_HARDWS_MIN_DISABLE разрешает уменьшать рабочий набор
	SetProcessWorkingSetSizeEx(
		hProcess,
		(SIZE_T)-1,      // минимальный размер
		(SIZE_T)-1,      // максимальный размер
		QUOTA_LIMITS_HARDWS_MIN_DISABLE
	);
}

struct FindPos { int a, b; };
static FindPos regexpSearch(const ustring& text, size_t startPos, const ustring& pattern, bool caseSensitive = false)
{
	if (startPos > text.count()) return { -1, - 1 };

	try 
	{
		// Используем шаблонный класс напрямую (вместо несуществующего u32regex)
		srell::basic_regex<Uint32> regex(
			pattern.data(),
			pattern.data() + pattern.count(),
			srell::regex_constants::ECMAScript | (caseSensitive ? srell::regex_constants::basic : srell::regex_constants::icase)
		);

		Uint32* start = text.data() + startPos;
		Uint32* end = text.data() + text.count();

		srell::match_results<Uint32*> what; // Результат с указателями

		// srell::regex_search работает с basic_regex
		if (srell::regex_search(start, end, what, regex)) return { 
			(int)(what[0].first - text.data()), 
			(int)(what[0].second - text.data()) 
		};
	}
	catch (const srell::regex_error&) 
	{
		return { -1, -1 };
	}

	return { -1, -1 };
}

static int regexpReplace(ustring& text, int startPos, int endPos, const ustring& pattern, const ustring& replace, bool caseSensitive = true)
{
	if (startPos > text.count()) return -1;
	try 
	{
		srell::basic_regex<Uint32> regex(
			pattern.data(),
			pattern.data() + pattern.count(),
			srell::regex_constants::ECMAScript | (caseSensitive ? srell::regex_constants::basic : srell::regex_constants::icase)
		);

		if (endPos < 0) endPos += text.count() + 1;

		const Uint32* searchStart = text.data() + startPos;
		const Uint32* textEnd = text.data() + endPos;
		srell::match_results<const Uint32*> what;

		if (!srell::regex_search(searchStart, textEnd, what, regex)) return -1;

		ptrdiff_t matchPos = what[0].first - text.data();
		ptrdiff_t matchLen = what[0].second - what[0].first;

		// Ключевое изменение: создаем std::basic_string<Uint32> из replace.data()
		std::basic_string<Uint32> replaceStr(replace.data(), replace.count());

		// Используем перегрузку regex_replace с std::basic_string для fmt
		std::basic_string<Uint32> replaced;
		srell::regex_replace(
			std::back_inserter(replaced),
			what[0].first,
			what[0].second,
			regex,
			replaceStr,  // теперь передаем std::basic_string<Uint32>, а не Uint32*
			srell::regex_constants::format_default
		);

		text.remove((int)matchPos, (int)matchLen);
		text.insert((int)matchPos, (Uint32*)replaced.c_str(), (int)replaced.size());

		return (int)(matchPos + replaced.size());
	}
	catch (const srell::regex_error&) 
	{
		return -1;
	}
}

//----------------------------------------------------------------------------------------
static std::string safeWideToUtf8(const WCHAR* wstr)
{
	if (!wstr || !*wstr) return "";
	int len = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, NULL, 0, NULL, NULL);
	if (len <= 0) return "";
	std::string result(len, '\0');
	WideCharToMultiByte(CP_UTF8, 0, wstr, -1, &result[0], len, NULL, NULL);
	if (!result.empty() && result.back() == '\0') result.pop_back();
	return result;
}

static std::string getFfprobePath()
{
	char exePath[MAX_PATH];
	GetModuleFileNameA(NULL, exePath, MAX_PATH);

	std::string path(exePath);
	size_t lastSlash = path.find_last_of("\\/");
	if (lastSlash != std::string::npos)
		path = path.substr(0, lastSlash + 1);

	path += "Res\\ffprobe.exe";
	return path;
}

// ============================================================================
// ДОПОЛНИТЕЛЬНАЯ ИНФОРМАЦИЯ ПО ТИПАМ ФАЙЛОВ
// ============================================================================

static void addAudioInfo(const std::string& utf8Path, Lines* result)
{
	std::string ffprobePath = getFfprobePath();

	if (GetFileAttributesA(ffprobePath.c_str()) == INVALID_FILE_ATTRIBUTES)
		return;

	// Конвертируем путь
	int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, NULL, 0);
	std::wstring wpath(wlen, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, &wpath[0], wlen);

	int ansiLen = WideCharToMultiByte(CP_ACP, 0, wpath.c_str(), -1, NULL, 0, NULL, NULL);
	std::string ansiPath(ansiLen, '\0');
	WideCharToMultiByte(CP_ACP, 0, wpath.c_str(), -1, &ansiPath[0], ansiLen, NULL, NULL);
	if (!ansiPath.empty() && ansiPath.back() == '\0') ansiPath.pop_back();

	std::string cmd = "\"" + ffprobePath + "\" -v quiet -print_format json -show_format -show_streams \"" + ansiPath + "\"";

	SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };
	HANDLE hStdOutRead, hStdOutWrite;
	if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0))
		return;

	SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0);

	PROCESS_INFORMATION pi = { 0 };
	STARTUPINFOA si = { 0 };
	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESTDHANDLES;
	si.hStdOutput = hStdOutWrite;
	si.hStdError = hStdOutWrite;

	std::vector<char> cmdBuf(cmd.begin(), cmd.end());
	cmdBuf.push_back('\0');

	BOOL success = CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, TRUE,
		CREATE_NO_WINDOW, NULL, NULL, &si, &pi);

	CloseHandle(hStdOutWrite);

	if (!success)
	{
		CloseHandle(hStdOutRead);
		return;
	}

	const DWORD BUFFER_SIZE = 131072;
	std::vector<char> buffer(BUFFER_SIZE);
	DWORD bytesRead = 0;
	std::string output;

	while (ReadFile(hStdOutRead, buffer.data(), BUFFER_SIZE - 1, &bytesRead, NULL) && bytesRead > 0)
		output.append(buffer.data(), bytesRead);

	WaitForSingleObject(pi.hProcess, 3000);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	CloseHandle(hStdOutRead);

	if (output.empty()) return;

	// Гибкий поиск значения
	auto findValue = [](const std::string& data, const std::string& key) -> std::string {
		std::string searchPattern = "\"" + key + "\"";
		size_t keyPos = data.find(searchPattern);
		if (keyPos == std::string::npos) return "";

		size_t colonPos = data.find(':', keyPos + searchPattern.length());
		if (colonPos == std::string::npos) return "";

		size_t valuePos = colonPos + 1;
		while (valuePos < data.size() && (data[valuePos] == ' ' || data[valuePos] == '\t'))
			valuePos++;

		if (valuePos >= data.size()) return "";

		if (data[valuePos] == '"')
		{
			valuePos++;
			size_t endPos = data.find('"', valuePos);
			if (endPos == std::string::npos) return "";
			return data.substr(valuePos, endPos - valuePos);
		}
		else
		{
			size_t endPos = valuePos;
			while (endPos < data.size() && data[endPos] != ',' && data[endPos] != '}' && data[endPos] != ' ' && data[endPos] != '\t' && data[endPos] != '\n')
				endPos++;
			return data.substr(valuePos, endPos - valuePos);
		}
		};

	// Из format (теги)
	std::string duration = findValue(output, "duration");
	std::string format_name = findValue(output, "format_name");
	std::string bitrate = findValue(output, "bit_rate");

	// Теги
	std::string title = findValue(output, "title");
	std::string artist = findValue(output, "artist");
	std::string album = findValue(output, "album");
	std::string date = findValue(output, "date");
	std::string genre = findValue(output, "genre");
	std::string track = findValue(output, "track");
	std::string comment = findValue(output, "comment");

	// Поиск аудиопотока
	std::string codec, sample_rate, channels, channel_layout, bits_per_sample, lossless;

	size_t streamsPos = output.find("\"streams\"");
	if (streamsPos != std::string::npos)
	{
		size_t arrayStart = output.find("[", streamsPos);
		if (arrayStart != std::string::npos)
		{
			size_t pos = arrayStart;
			int depth = 0;
			size_t streamStart = 0;
			bool inStream = false;

			for (size_t i = arrayStart; i < output.size(); i++)
			{
				if (output[i] == '{')
				{
					if (depth == 0) streamStart = i;
					depth++;
					inStream = true;
				}
				else if (output[i] == '}')
				{
					depth--;
					if (depth == 0 && inStream)
					{
						std::string streamBlock = output.substr(streamStart, i - streamStart + 1);
						std::string codecType = findValue(streamBlock, "codec_type");

						if (codecType == "audio")
						{
							codec = findValue(streamBlock, "codec_name");
							sample_rate = findValue(streamBlock, "sample_rate");
							channels = findValue(streamBlock, "channels");
							channel_layout = findValue(streamBlock, "channel_layout");
							bits_per_sample = findValue(streamBlock, "bits_per_sample");

							// Определяем lossless
							if (codec == "flac" || codec == "alac" || codec == "wav" ||
								codec == "pcm_s16le" || codec == "pcm_s24le" || codec == "pcm_s32le" ||
								codec == "ape" || codec == "wv" || codec == "dts" ||
								codec == "truehd" || codec == "mlp")
								lossless = "yes";
							else
								lossless = "no";
							break;
						}
						inStream = false;
					}
				}
			}
		}
	}

	// Формирование вывода
	result->add(new ustring("--- Audio Info ---"));

	if (!duration.empty())
	{
		double sec = atof(duration.c_str());
		int minutes = (int)(sec / 60);
		int seconds = (int)(sec - minutes * 60);
		if (minutes > 0)
			result->add(new ustring("  Duration: " + ustring(std::to_string(minutes) + "m " + std::to_string(seconds) + "s")));
		else
			result->add(new ustring("  Duration: " + ustring(std::to_string(seconds) + "s")));
	}

	// Теги (если есть)
	if (!title.empty() && title != "0") result->add(new ustring("  Title: " + ustring(title)));
	if (!artist.empty() && artist != "0") result->add(new ustring("  Artist: " + ustring(artist)));
	if (!album.empty() && album != "0") result->add(new ustring("  Album: " + ustring(album)));
	if (!date.empty() && date != "0") result->add(new ustring("  Date: " + ustring(date)));
	if (!genre.empty() && genre != "0") result->add(new ustring("  Genre: " + ustring(genre)));
	if (!track.empty() && track != "0") result->add(new ustring("  Track: " + ustring(track)));

	if (!codec.empty()) result->add(new ustring("  Codec: " + ustring(codec)));

	if (!lossless.empty())
		result->add(new ustring("  Lossless: " + ustring(lossless == "yes" ? "YES" : "no")));

	if (!sample_rate.empty() && sample_rate != "0")
	{
		int rate = atoi(sample_rate.c_str());
		if (rate >= 1000)
			result->add(new ustring("  Sample rate: " + ustring(std::to_string(rate / 1000) + "." + std::to_string((rate % 1000) / 100) + " kHz")));
		else
			result->add(new ustring("  Sample rate: " + ustring(sample_rate) + " Hz"));
	}

	if (!channels.empty() && channels != "0")
	{
		int ch = atoi(channels.c_str());
		std::string chStr;
		switch (ch)
		{
		case 1: chStr = "Mono"; break;
		case 2: chStr = "Stereo"; break;
		case 6: chStr = "5.1"; break;
		case 8: chStr = "7.1"; break;
		default: chStr = channels + " channels";
		}
		result->add(new ustring("  Channels: " + ustring(chStr)));
	}

	if (!channel_layout.empty() && channel_layout != "unknown")
		result->add(new ustring("  Layout: " + ustring(channel_layout)));

	if (!bits_per_sample.empty() && bits_per_sample != "0")
		result->add(new ustring("  Bit depth: " + ustring(bits_per_sample) + " bit"));

	if (!bitrate.empty())
	{
		// Очищаем строку
		std::string cleanBitrate = bitrate;
		cleanBitrate.erase(std::remove_if(cleanBitrate.begin(), cleanBitrate.end(),
			[](char c) { return !std::isdigit(c); }), cleanBitrate.end());

		if (!cleanBitrate.empty()) {
			long long br = std::stoll(cleanBitrate) / 1000;
			result->add(new ustring("  Bitrate: " + ustring(std::to_string(br) + " kbps")));
		}
	}

	if (!format_name.empty()) result->add(new ustring("  Container: " + ustring(format_name)));

	if (!comment.empty() && comment != "0")
		result->add(new ustring("  Comment: " + ustring(comment)));
}

static void addVideoInfo(const std::string& utf8Path, Lines* result)
{
	std::string ffprobePath = getFfprobePath();

	if (GetFileAttributesA(ffprobePath.c_str()) == INVALID_FILE_ATTRIBUTES)
		return;

	// Конвертируем путь UTF-8 → UTF-16 → ANSI
	int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, NULL, 0);
	std::wstring wpath(wlen, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, &wpath[0], wlen);

	int ansiLen = WideCharToMultiByte(CP_ACP, 0, wpath.c_str(), -1, NULL, 0, NULL, NULL);
	std::string ansiPath(ansiLen, '\0');
	WideCharToMultiByte(CP_ACP, 0, wpath.c_str(), -1, &ansiPath[0], ansiLen, NULL, NULL);
	if (!ansiPath.empty() && ansiPath.back() == '\0') ansiPath.pop_back();

	std::string cmd = "\"" + ffprobePath + "\" -v quiet -print_format json -show_format -show_streams \"" + ansiPath + "\"";

	SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };
	HANDLE hStdOutRead, hStdOutWrite;
	if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0))
		return;

	SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0);

	PROCESS_INFORMATION pi = { 0 };
	STARTUPINFOA si = { 0 };
	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESTDHANDLES;
	si.hStdOutput = hStdOutWrite;
	si.hStdError = hStdOutWrite;

	std::vector<char> cmdBuf(cmd.begin(), cmd.end());
	cmdBuf.push_back('\0');

	BOOL success = CreateProcessA(NULL, cmdBuf.data(), NULL, NULL, TRUE,
		CREATE_NO_WINDOW, NULL, NULL, &si, &pi);

	CloseHandle(hStdOutWrite);

	if (!success)
	{
		CloseHandle(hStdOutRead);
		return;
	}

	const DWORD BUFFER_SIZE = 131072;
	std::vector<char> buffer(BUFFER_SIZE);
	DWORD bytesRead = 0;
	std::string output;

	while (ReadFile(hStdOutRead, buffer.data(), BUFFER_SIZE - 1, &bytesRead, NULL) && bytesRead > 0)
		output.append(buffer.data(), bytesRead);

	WaitForSingleObject(pi.hProcess, 3000);
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	CloseHandle(hStdOutRead);

	if (output.empty()) return;

	// Функция для поиска значения в конкретном блоке
	auto findValueInBlock = [](const std::string& block, const std::string& key) -> std::string {
		std::string searchPattern = "\"" + key + "\"";
		size_t keyPos = block.find(searchPattern);
		if (keyPos == std::string::npos) return "";

		size_t colonPos = block.find(':', keyPos + searchPattern.length());
		if (colonPos == std::string::npos) return "";

		size_t valuePos = colonPos + 1;
		while (valuePos < block.size() && (block[valuePos] == ' ' || block[valuePos] == '\t'))
			valuePos++;

		if (valuePos >= block.size()) return "";

		if (block[valuePos] == '"') {
			valuePos++;
			size_t endPos = block.find('"', valuePos);
			if (endPos == std::string::npos) return "";
			return block.substr(valuePos, endPos - valuePos);
		}
		else {
			size_t endPos = valuePos;
			while (endPos < block.size() && block[endPos] != ',' && block[endPos] != '}' &&
				block[endPos] != ' ' && block[endPos] != '\t' && block[endPos] != '\n')
				endPos++;
			return block.substr(valuePos, endPos - valuePos);
		}
		};

	// === НАХОДИМ СЕКЦИЮ "format" ===
	size_t formatPos = output.find("\"format\"");
	if (formatPos == std::string::npos) return;

	// Находим начало объекта format
	size_t formatStart = output.find("{", formatPos);
	if (formatStart == std::string::npos) return;

	// Находим конец объекта format (считаем скобки)
	int depth = 0;
	size_t formatEnd = formatStart;
	for (size_t i = formatStart; i < output.size(); i++) {
		if (output[i] == '{') depth++;
		else if (output[i] == '}') {
			depth--;
			if (depth == 0) {
				formatEnd = i;
				break;
			}
		}
	}

	std::string formatBlock = output.substr(formatStart, formatEnd - formatStart + 1);

	// === БЕРЕМ ДАННЫЕ ИЗ СЕКЦИИ "format" ===
	std::string duration = findValueInBlock(formatBlock, "duration");
	std::string bitrate = findValueInBlock(formatBlock, "bit_rate");
	std::string format_name = findValueInBlock(formatBlock, "format_name");

	// === ПОИСК ВИДЕОПОТОКА ===
	std::string codec, width, height, fps, field_order, pix_fmt, color_range,
		bits_per_raw_sample, profile, bit_depth, avg_frame_rate;

	size_t streamsPos = output.find("\"streams\"");
	if (streamsPos != std::string::npos)
	{
		size_t arrayStart = output.find("[", streamsPos);
		if (arrayStart != std::string::npos)
		{
			size_t pos = arrayStart;
			int depth2 = 0;
			size_t streamStart = 0;
			bool inStream = false;

			for (size_t i = arrayStart; i < output.size(); i++)
			{
				if (output[i] == '{')
				{
					if (depth2 == 0) streamStart = i;
					depth2++;
					inStream = true;
				}
				else if (output[i] == '}')
				{
					depth2--;
					if (depth2 == 0 && inStream)
					{
						std::string streamBlock = output.substr(streamStart, i - streamStart + 1);
						std::string codecType = findValueInBlock(streamBlock, "codec_type");

						if (codecType == "video")
						{
							codec = findValueInBlock(streamBlock, "codec_name");
							width = findValueInBlock(streamBlock, "width");
							height = findValueInBlock(streamBlock, "height");
							field_order = findValueInBlock(streamBlock, "field_order");
							pix_fmt = findValueInBlock(streamBlock, "pix_fmt");
							color_range = findValueInBlock(streamBlock, "color_range");
							bits_per_raw_sample = findValueInBlock(streamBlock, "bits_per_raw_sample");
							profile = findValueInBlock(streamBlock, "profile");
							bit_depth = findValueInBlock(streamBlock, "bit_depth");
							fps = findValueInBlock(streamBlock, "r_frame_rate");
							avg_frame_rate = findValueInBlock(streamBlock, "avg_frame_rate");
							break;
						}
						inStream = false;
					}
				}
			}
		}
	}

	// Обработка частоты кадров
	if (!fps.empty())
	{
		size_t slash = fps.find('/');
		if (slash != std::string::npos && slash + 1 < fps.size())
		{
			double num = atof(fps.substr(0, slash).c_str());
			double den = atof(fps.substr(slash + 1).c_str());
			if (den > 0) fps = std::to_string(num / den);
		}
	}

	// === ФОРМИРОВАНИЕ ВЫВОДА ===
	result->add(new ustring("--- Video Info ---"));

	if (!duration.empty())
	{
		double sec = atof(duration.c_str());
		int hours = (int)(sec / 3600);
		int minutes = (int)((sec - hours * 3600) / 60);
		int seconds = (int)(sec - hours * 3600 - minutes * 60);
		if (hours > 0)
			result->add(new ustring("  Duration: " + ustring(std::to_string(hours) + "h " + std::to_string(minutes) + "m " + std::to_string(seconds) + "s")));
		else if (minutes > 0)
			result->add(new ustring("  Duration: " + ustring(std::to_string(minutes) + "m " + std::to_string(seconds) + "s")));
		else
			result->add(new ustring("  Duration: " + ustring(std::to_string(seconds) + "s")));
	}

	if (!codec.empty()) result->add(new ustring("  Codec: " + ustring(codec)));
	if (!width.empty() && !height.empty()) result->add(new ustring("  Resolution: " + ustring(width + "x" + height)));

	if (!fps.empty())
	{
		double f = atof(fps.c_str());
		char fpsBuf[32];
		snprintf(fpsBuf, sizeof(fpsBuf), "  Frame rate: %.2f fps", f);
		result->add(new ustring(fpsBuf));
	}

	if (!avg_frame_rate.empty() && avg_frame_rate != fps)
	{
		double f = atof(avg_frame_rate.c_str());
		char fpsBuf[32];
		snprintf(fpsBuf, sizeof(fpsBuf), "  Avg frame rate: %.2f fps", f);
		result->add(new ustring(fpsBuf));
	}

	if (!field_order.empty())
	{
		if (field_order == "progressive")
			result->add(new ustring("  Scan type: Progressive"));
		else
			result->add(new ustring("  Scan type: INTERLACED (!) - " + ustring(field_order)));
	}

	if (!pix_fmt.empty()) result->add(new ustring("  Pixel format: " + ustring(pix_fmt)));
	if (!color_range.empty()) result->add(new ustring("  Color range: " + ustring(color_range)));
	if (!bits_per_raw_sample.empty() && bits_per_raw_sample != "0")
		result->add(new ustring("  Bits per raw sample: " + ustring(bits_per_raw_sample)));
	if (!bit_depth.empty() && bit_depth != "0")
		result->add(new ustring("  Bit depth: " + ustring(bit_depth) + " bit"));
	if (!profile.empty() && profile != "unknown")
		result->add(new ustring("  Profile: " + ustring(profile)));
	if (!format_name.empty()) result->add(new ustring("  Container: " + ustring(format_name)));

	// === ВЫВОД БИТРЕЙТА ИЗ СЕКЦИИ FORMAT ===
	if (!bitrate.empty())
	{
		// Очищаем строку от мусора
		std::string cleanBitrate;
		for (char c : bitrate) {
			if (std::isdigit(static_cast<unsigned char>(c))) {
				cleanBitrate += c;
			}
		}

		if (!cleanBitrate.empty()) {
			long long br = std::stoll(cleanBitrate) / 1000; // Переводим в кбит/с
			result->add(new ustring("  Bitrate: " + ustring(std::to_string(br) + " kbps")));
		}
	}
}

static void addImageInfo(const std::string& utf8Path, Lines* result)
{
	try
	{
		// Для stb_image нужен путь в системной кодировке
		// В Windows это обычно CP1251, а utf8Path в UTF-8
		// Конвертируем UTF-8 в ANSI для stbi_info
		int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, NULL, 0);
		std::wstring wpath(wlen, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, &wpath[0], wlen);

		int ansiLen = WideCharToMultiByte(CP_ACP, 0, wpath.c_str(), -1, NULL, 0, NULL, NULL);
		std::string ansiPath(ansiLen, '\0');
		WideCharToMultiByte(CP_ACP, 0, wpath.c_str(), -1, &ansiPath[0], ansiLen, NULL, NULL);

		int width, height, channels;
		if (stbi_info(ansiPath.c_str(), &width, &height, &channels))
		{
			result->add(new ustring("--- Image Info ---"));
			result->add(new ustring("  Width: " + ustring(std::to_string(width)) + " px"));
			result->add(new ustring("  Height: " + ustring(std::to_string(height)) + " px"));

			const char* colorType = "";
			switch (channels)
			{
			case 1: colorType = "Grayscale"; break;
			case 2: colorType = "Grayscale + Alpha"; break;
			case 3: colorType = "RGB"; break;
			case 4: colorType = "RGBA"; break;
			}
			result->add(new ustring(std::string("  Color: ") + colorType));

			float aspect = (float)width / (float)height;
			char aspectBuf[32];
			snprintf(aspectBuf, sizeof(aspectBuf), "  Aspect: %.3f:1", aspect);
			result->add(new ustring(aspectBuf));
		}
	}
	catch (...) {}
}


static void addExecutableInfo(const std::wstring& wpath, Lines* result)
{
	try
	{
		DWORD verHandle = 0;
		DWORD verSize = GetFileVersionInfoSizeW(wpath.c_str(), &verHandle);
		if (verSize > 0)
		{
			std::vector<BYTE> verData(verSize);
			if (GetFileVersionInfoW(wpath.c_str(), 0, verSize, verData.data()))
			{
				VS_FIXEDFILEINFO* pFileInfo = nullptr;
				UINT puLenFileInfo = 0;
				if (VerQueryValueW(verData.data(), L"\\", (VOID**)&pFileInfo, &puLenFileInfo))
				{
					char version[100];
					sprintf_s(version, sizeof(version), "--- Version: %d.%d.%d.%d ---",
						HIWORD(pFileInfo->dwFileVersionMS),
						LOWORD(pFileInfo->dwFileVersionMS),
						HIWORD(pFileInfo->dwFileVersionLS),
						LOWORD(pFileInfo->dwFileVersionLS));
					result->add(new ustring(version));
				}
			}
		}
	}
	catch (...) {}
}

static void addOwnerInfo(const std::wstring& wpath, Lines* result)
{
	try
	{
		PSECURITY_DESCRIPTOR pSD = nullptr;
		PSID pSidOwner = nullptr;
		DWORD dwRtnCode = GetNamedSecurityInfoW(wpath.c_str(), SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION,
			&pSidOwner, NULL, NULL, NULL, &pSD);
		if (dwRtnCode == ERROR_SUCCESS && pSidOwner)
		{
			WCHAR ownerName[256];
			WCHAR domainName[256];
			DWORD ownerNameLen = 256;
			DWORD domainNameLen = 256;
			SID_NAME_USE sidType;

			if (LookupAccountSidW(NULL, pSidOwner, ownerName, &ownerNameLen,
				domainName, &domainNameLen, &sidType))
				result->add(new ustring("Owner: " + ustring(safeWideToUtf8(ownerName))));
			LocalFree(pSD);
		}
	}
	catch (...) {}
}

Lines* getExtendedFileInfo(const ustring& filePath)
{
	Lines* result = new Lines();

	try
	{
		std::string utf8Path = filePath.utf8();
		int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, NULL, 0);
		std::wstring wpath(wlen, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, utf8Path.c_str(), -1, &wpath[0], wlen);

		DWORD attrs = GetFileAttributesW(wpath.c_str());
		if (attrs == INVALID_FILE_ATTRIBUTES)
		{
			result->add(new ustring("File not found or inaccessible"));
			return result;
		}

		// ====================================================================
		// 1. БАЗОВАЯ ИНФОРМАЦИЯ
		// ====================================================================

		WCHAR fullPath[MAX_PATH];
		GetFullPathNameW(wpath.c_str(), MAX_PATH, fullPath, NULL);
		result->add(new ustring("Path: " + ustring(safeWideToUtf8(fullPath))));

		WCHAR* fileName = PathFindFileNameW(fullPath);
		result->add(new ustring("Name: " + ustring(safeWideToUtf8(fileName))));

		WCHAR* extension = PathFindExtensionW(fileName);
		std::string extLower;
		if (extension && *extension)
		{
			std::string ext = safeWideToUtf8(extension + 1);
			extLower = ext;
			for (char& c : extLower) c = tolower(c);
			result->add(new ustring("Extension: " + ustring(extLower)));
		}
		else
		{
			result->add(new ustring("Extension: none"));
			extLower = "";
		}

		SHFILEINFOW sfi = { 0 };
		if (SHGetFileInfoW(wpath.c_str(), 0, &sfi, sizeof(sfi), SHGFI_TYPENAME) && sfi.szTypeName[0])
			result->add(new ustring("Type: " + ustring(safeWideToUtf8(sfi.szTypeName))));
		else
			result->add(new ustring("Type: Unknown"));

		// ====================================================================
		// 2. АТРИБУТЫ ФАЙЛА
		// ====================================================================

		WIN32_FILE_ATTRIBUTE_DATA fad;
		if (GetFileAttributesExW(wpath.c_str(), GetFileExInfoStandard, &fad))
		{
			ULARGE_INTEGER fileSize;
			fileSize.LowPart = fad.nFileSizeLow;
			fileSize.HighPart = fad.nFileSizeHigh;
			unsigned long long size = fileSize.QuadPart;

			std::string sizeStr;
			if (size < 1024)
				sizeStr = std::to_string(size) + " bytes";
			else if (size < 1024 * 1024)
				sizeStr = std::to_string(size / 1024) + " KB (" + std::to_string(size) + " bytes)";
			else if (size < 1024 * 1024 * 1024)
				sizeStr = std::to_string(size / (1024 * 1024)) + " MB (" +
				std::to_string(size / 1024) + " KB)";
			else
				sizeStr = std::to_string(size / (1024 * 1024 * 1024)) + " GB (" +
				std::to_string(size / (1024 * 1024)) + " MB)";

			result->add(new ustring("Size: " + ustring(sizeStr)));

			SYSTEMTIME st;
			char timeBuf[100];

			FileTimeToSystemTime(&fad.ftCreationTime, &st);
			sprintf_s(timeBuf, sizeof(timeBuf), "%02d.%02d.%04d %02d:%02d:%02d",
				st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute, st.wSecond);
			result->add(new ustring(std::string("Created: ") + timeBuf));

			FileTimeToSystemTime(&fad.ftLastWriteTime, &st);
			sprintf_s(timeBuf, sizeof(timeBuf), "%02d.%02d.%04d %02d:%02d:%02d",
				st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute, st.wSecond);
			result->add(new ustring(std::string("Modified: ") + timeBuf));

			FileTimeToSystemTime(&fad.ftLastAccessTime, &st);
			sprintf_s(timeBuf, sizeof(timeBuf), "%02d.%02d.%04d %02d:%02d:%02d",
				st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute, st.wSecond);
			result->add(new ustring(std::string("Accessed: ") + timeBuf));
		}

		std::string attrsStr = "Attributes: ";
		if (attrs & FILE_ATTRIBUTE_READONLY) attrsStr += "ReadOnly ";
		if (attrs & FILE_ATTRIBUTE_HIDDEN) attrsStr += "Hidden ";
		if (attrs & FILE_ATTRIBUTE_SYSTEM) attrsStr += "System ";
		if (attrs & FILE_ATTRIBUTE_ARCHIVE) attrsStr += "Archive ";
		if (attrs & FILE_ATTRIBUTE_DIRECTORY) attrsStr += "Directory ";
		if (attrs & FILE_ATTRIBUTE_COMPRESSED) attrsStr += "Compressed ";
		if (attrs & FILE_ATTRIBUTE_ENCRYPTED) attrsStr += "Encrypted ";
		result->add(new ustring(attrsStr));

		// ====================================================================
		// 3. ВЛАДЕЛЕЦ (В САМОМ КОНЦЕ)
		// ====================================================================

		addOwnerInfo(wpath, result);

		// ====================================================================
		// 4. ДОПОЛНИТЕЛЬНАЯ ИНФОРМАЦИЯ (по расширению)
		// ====================================================================

		// Изображения
		if (extLower == "jpg" || extLower == "jpeg" || extLower == "png" ||
			extLower == "bmp" || extLower == "gif" || extLower == "tga" ||
			extLower == "psd" || extLower == "hdr" || extLower == "pic" || extLower == "ppm")
		{
			addImageInfo(utf8Path, result);
		}
		// Видео
		else if (extLower == "mp4" || extLower == "avi" || extLower == "mkv" ||
			extLower == "mov" || extLower == "wmv" || extLower == "flv" ||
			extLower == "webm" || extLower == "m4v" || extLower == "mpg" || extLower == "mpeg")
		{
			addVideoInfo(utf8Path, result);
		}
		// Исполняемые файлы
		else if (extLower == "exe" || extLower == "dll" || extLower == "sys")
		{
			addExecutableInfo(wpath, result);
		}
		else if (extLower == "mp3" || extLower == "wav" || extLower == "flac" ||
			extLower == "aac" || extLower == "m4a" || extLower == "ogg" ||
			extLower == "opus" || extLower == "wma" || extLower == "ape" ||
			extLower == "dff" || extLower == "dsf" || extLower == "wv" || extLower == "aiff")
		{
			addAudioInfo(utf8Path, result);
		}
	}
	catch (...)
	{
		result->add(new ustring("Error reading file info"));
	}

	return result;
}

unsigned char* getRGBAIcon16x16(const ustring& file, int* outWidth, int* outHeight)
{
	string spath = file.utf8();
	int wlen = MultiByteToWideChar(CP_UTF8, 0, spath.c_str(), -1, NULL, 0);
	std::wstring wpath(wlen, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, spath.c_str(), -1, &wpath[0], wlen);
	const wchar_t* path = wpath.c_str();

	SHFILEINFOW fileInfo = { 0 };

	// Запрашиваем МАЛЕНЬКУЮ иконку (16x16)
	UINT flags = SHGFI_ICON | SHGFI_SMALLICON;

	DWORD attribs = FILE_ATTRIBUTE_NORMAL;
	if (GetFileAttributesW(path) & FILE_ATTRIBUTE_DIRECTORY)
	{
		attribs = FILE_ATTRIBUTE_DIRECTORY;
		flags |= SHGFI_ADDOVERLAYS;
	}

	SHGetFileInfoW(path, attribs, &fileInfo, sizeof(fileInfo), flags);
	HICON hIcon = fileInfo.hIcon;

	if (!hIcon) return nullptr;

	// Принудительно устанавливаем размер 16x16
	int width = 16;
	int height = 16;
	*outWidth = width;
	*outHeight = height;

	// Получаем информацию об иконке
	ICONINFO iconInfo = { 0 };
	if (!GetIconInfo(hIcon, &iconInfo))
	{
		DestroyIcon(hIcon);
		return nullptr;
	}

	// Создаём 32-битный битмап для ARGB
	HDC hdc = GetDC(NULL);
	HDC hdcMem = CreateCompatibleDC(hdc);

	BITMAPINFO bmi = { 0 };
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = width;
	bmi.bmiHeader.biHeight = -height;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	unsigned char* pixels = new unsigned char[width * height * 4];
	unsigned char* bits = nullptr;
	HBITMAP hBitmap32 = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void**)&bits, NULL, 0);

	if (!hBitmap32 || !bits)
	{
		delete[] pixels;
		DeleteDC(hdcMem);
		ReleaseDC(NULL, hdc);
		DeleteObject(iconInfo.hbmMask);
		if (iconInfo.hbmColor) DeleteObject(iconInfo.hbmColor);
		DestroyIcon(hIcon);
		return nullptr;
	}

	// Рисуем иконку в 32-битный битмап с нужным размером
	HBITMAP hOldBmp = (HBITMAP)SelectObject(hdcMem, hBitmap32);

	// Заливаем прозрачным
	RECT rect = { 0, 0, width, height };
	HBRUSH brush = CreateSolidBrush(RGB(0, 0, 0));
	FillRect(hdcMem, &rect, brush);
	DeleteObject(brush);

	// Рисуем иконку, принудительно масштабируя до 16x16
	DrawIconEx(hdcMem, 0, 0, hIcon, width, height, 0, NULL, DI_NORMAL);

	// Копируем пиксели
	memcpy(pixels, bits, width * height * 4);

	// Очистка
	SelectObject(hdcMem, hOldBmp);
	DeleteDC(hdcMem);
	ReleaseDC(NULL, hdc);
	DeleteObject(hBitmap32);
	DeleteObject(iconInfo.hbmMask);
	if (iconInfo.hbmColor) DeleteObject(iconInfo.hbmColor);
	DestroyIcon(hIcon);

	return pixels;
}
