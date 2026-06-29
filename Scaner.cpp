#ifndef Scaner_cpp
#define Scaner_cpp
#include "Scaner.hpp"

double round(double value, int decimalPlaces, bool makeRound)
{
	double m = pow(10, decimalPlaces);
	double res = makeRound ? round(value * m) / (m - 1E-12) : floor(value * m) / (m - 1E-12);
	return res;
}

ustring numberFormat(double value, int radix, bool normalMode, int afterCount, double min, double max)
{
	value = std::min(std::max(value, min), max);
	if (std::abs(value) >= 1E9 || std::abs(value) < 1E-9) normalMode = true;
	ustring s;
	bool sign = false;
	if (value < 0)
	{
		value = -value;
		sign = true;
	}
	bool wasPoint = false;
	double log, ival = value;
	Uint32 c;
	double x;
	if (radix != 2 && radix != 8 && radix != 16) radix = 10;
	if (normalMode)
	{
		if (value == 0) s.add('0');
		else
		{
			log = floor(log10(value) / log10(radix));
			ival = pow(radix, log);
			value /= ival;
			c = (Uint32)(value);
			c += c >= 10 ? 'A' - 10 : '0';
			s.add(c);
		}
	}
	else
	{
		while (true)
		{
			x = floor(ival / radix);
			c = (Uint32)(ival - x * radix);
			c += c >= 10 ? 'A' - 10 : '0';
			ival = x;
			s.insert(0, c);
			if ((Uint32)x == 0) break;
		}
	}

	double trunc = value - floor(value) + 1E-12;
	bool needZ = afterCount != INT_MAX;
	if (afterCount > 10) afterCount = 10;
	if (afterCount > 0)
	{
		s.add('.');
		ival = floor(trunc * pow(radix, afterCount));
		int idx = s.count(), ci = 0;
		while (true)
		{
			x = floor(ival / radix);
			c = (Uint32)(ival - x * radix);
			c += c >= 10 ? 'A' - 10 : '0';
			ival = x;
			s.insert(idx, c);
			ci++;
			if ((Uint32)x == 0) break;
		}
		for (int i = ci; i < afterCount; i++) s.insert(idx, '0');
	}
	if (!needZ && afterCount)
	{
		int idx = -1, l = s.count();
		for (int i = l - 1; i >= 0; i--)
		{
			c = s.at(i);
			if (c != '0')
			{
				idx = i + 1;
				if (c == '.') idx++;
				break;
			}
		}
		if (idx >= 0 && idx < l) s.remove(idx, l - idx);
	}
	if (normalMode)
	{
		char ch = 'E';
		if (radix == 8) ch = 'O';
		else if (radix == 2) ch = 'B';
		else if (radix == 16) ch = 'X';
		s.add(ch);
		if (value == 0) s.add('0');
		else
		{
			if (log < 0)
			{
				s.add('-');
				log = -log;
			}
			int l = s.count();
			while (true)
			{
				x = floor(log / radix);
				c = (Uint32)(log - x * radix);
				c += c >= 10 ? 'A' - 10 : '0';
				log = x;
				s.insert(l, c);
				if ((Uint32)x == 0) break;
			}
		}
	}
	if (radix == 8)
	{
		s.insert(0, '0');
		s.insert(0, 'o');
	}
	else if (radix == 2)
	{
		s.insert(0, '0');
		s.insert(1, 'b');
	}
	else if (radix == 16)
	{
		s.insert(0, '0');
		s.insert(1, 'x');
	}
	if (sign) s.insert(0, '-');
	return s;
}

//-----------------------------------------------------------------------------------

ustring lexTypeStr(LexType lt)
{
	static const char* names[] = {
		"none", "missing", "comment", "EOLn", 
		"string", "number", "identifier", "operator", "unknown"
	};
	
	int index = lt;
	if (lt < ltNone || lt > ltOper) index = 8;
	return ustring(names[index]);
}

//-----------------------------------------------------------------------------------

Lexem::Lexem()
{
	_name = nullptr;
	_svalue = nullptr;
	_dvalue = 0;
	_str = 0;
	_row = 0;
	_pos = 0;
	_type = ltNone;
}

void Lexem::init(Lexem& l, bool copy)
{
	if (copy)
	{
		tagSet(&_name, l._name ? new ustring(*l._name) : nullptr);
		tagSet(&_svalue, l._svalue ? new ustring(*l._svalue) : nullptr);
	}
	else
	{
		tagSet(&_name, l._name);
		tagSet(&_svalue, l._svalue);
	}
	_dvalue = l._dvalue;
	_str = l._str;
	_row = l._row;
	_pos = l._pos;
	_type = l._type;
}

Lexem::Lexem(Lexem& l)
{
	_name = nullptr;
	_svalue = nullptr;
	init(l, true);
}

Lexem::~Lexem()
{
	tagFree(_name);
	tagFree(_svalue);
}

ustring Lexem::print(int t)
{
	ustring space, tab;
	space.count(t * tabSpaceCount);
	tab.count(tabSpaceCount);

	return space + "lexem" + sEOLn +
		space + "{" + sEOLn +
		space + tab + "type: " + ustring(std::to_string(type())) + "; \\\\" + lexTypeStr(type()) + sEOLn +
		space + tab + "name: \"" + *name() + "\";" + sEOLn +
		space + tab + "dvalue: " + std::to_string(dvalue()) + ";" + sEOLn +
		space + tab + "svalue: \"" + *svalue() + "\";" + sEOLn +
		space + tab + "str: " + std::to_string(str()) + ";" + sEOLn +
		space + tab + "row: " + std::to_string(row()) + ";" + sEOLn +
		space + tab + "pos: " + std::to_string(pos()) + ";" + sEOLn +
		space + "};";
}

//-----------------------------------------------------------------------------------

State::State(int p, int s, int r, int c, int e)
{
	_error = e;
	_pos = p;
	_str = s;
	_row = r;
	_count = c;
}

//-----------------------------------------------------------------------------------

int addMessage(const char* s) 
{ 
	Messages.add(new ustring(s));
	return Messages.count() - 1;
}

bool addScanerMessages()
{
	Messages.global(true);
	addMessage("");
	addMessage("must be \"\'\"");
	addMessage("must be \"\"\"");
	addMessage("must be special character");
	addMessage("must be \"*)\"");
	addMessage("unknown symbol");
	return true;
}

bool resAddScanerMessages = addScanerMessages();

//-----------------------------------------------------------------------------------

void Scaner::addOper(ustring* s)
{
	if (s && s->count() && !_opers.contains(*s))
	{
		_opers.add(s);
		if (_firstOpersChars.find(s->at(0)) < 0) _firstOpersChars.add(s->at(0));
	}
}

void Scaner::delOper(ustring& s)
{
	if (s.count())
	{
		_firstOpersChars.clear();
		int j = -1;
		for (int i = 0, c = _opers.count(); i < c; i++)
		{
			ustring* curr = _opers.at(i);
			if (*curr != s)
			{
				if (curr->count() && _firstOpersChars.find(curr->at(0)) < 0) _firstOpersChars.add(curr->at(0));
			}
			else j = i;
		}
		if (j >= 0) _opers.remove(j, 1);
	}
}

void Scaner::text(ustring* text)
{
	tagSet(&_text, text);
	if (_text)
	{
		_text_data = _text->data();
		_text_len = _text->count();
	}
	else
	{
		_text_data = nullptr;
		_text_len = 0;
	}
	_pos = 0;
	_str = 1;
	_row = 1;
	_error = 0;
	if (_states) _states->clear();
	clear();
}

void Scaner::text(Lines* text)
{
	if (text)
	{
		ustring* joined = text->njoin(sEOLn);
		tagSet(&_text, joined);
		_text_data = _text->data();
		_text_len = _text->count();
	}
	else
	{
		tagSet(&_text, nullptr);
		_text_data = nullptr;
		_text_len = 0;
	}
	_pos = 0;
	_str = 1;
	_row = 1;
	_error = 0;
	if (_states) _states->clear();
	_multiStrings = true;
	clear();
}

Scaner::Scaner(ustring* t, bool cl)
{
	_text = t;
	tagLink(_text);
	if (_text)
	{
		_text_data = _text->data();
		_text_len = _text->count();
	}
	else
	{
		_text_data = nullptr;
		_text_len = 0;
	}
	_states = nullptr;
	_pos = 0;
	_str = 1;
	_row = 1;
	_lexMiss = false;
	_error = 0;
	_createLexems = cl;
	_ignoreErrors = false;
	_multiStrings = true;
	_firstOpersChars_valid = false;
}

Scaner::Scaner(Lines* l, bool cl)
{
	_text = l ? l->njoin(sEOLn) : nullptr;
	tagLink(_text);
	if (_text)
	{
		_text_data = _text->data();
		_text_len = _text->count();
	}
	else
	{
		_text_data = nullptr;
		_text_len = 0;
	}
	_states = nullptr;
	_pos = 0;
	_str = 1;
	_row = 1;
	_lexMiss = false;
	_error = 0;
	_createLexems = cl;
	_ignoreErrors = false;
	_multiStrings = true;
	_firstOpersChars_valid = false;
}

Scaner::~Scaner()
{
	tagFree(_text);
	tagFree(_states);
}

void Scaner::pushState()
{
	State* s = new State(_pos, _str, _row, count(), _error);
	if (!_states) _states = new States;
	_states->add(s);
}

void Scaner::popState()
{
	int c = _states->count();
	if (!_states || !c) return;
	State* s = _states->at(--c);
	_error = s->error();
	count(s->count());
	_pos = s->pos();
	_str = s->str();
	_row = s->row();
	_states->remove(c, 1);
}

Uint32 Scaner::curr(int dc)
{
	int c = _pos + dc;
	if (c < 0 || c >= _text_len) return chEOF;
	return _text_data[c];
}

void Scaner::next(int dc)
{
	_pos += dc;
	_row += dc;
}

int Scaner::mantissa(Uint32 m)
{
	switch (m)
	{
		case 'b':
		case 'B':
			return 2;
		case 'o':
		case 'O':
			return 8;
		case 'e':
		case 'E':
		case 't':
		case 'T':
			return 10;
		case 'x':
		case 'X':
		case 'u':
		case 'U':
			return 16;
	}
	return 0;
}

bool Scaner::isDigit(Uint32 m, Uint32 n)
{
	switch (m)
	{
		case 'b':
		case 'B':
			return n == '0' || n == '1';
		case 'o':
		case 'O':
			return n >= '0' && n <= '7';
		case 'e':
		case 'E':
		case 't':
		case 'T':
			return n >= '0' && n <= '9';
		case 'x':
		case 'X':
		case 'u':
		case 'U':
			return n >= '0' && n <= '9' || n >= 'a' && n <= 'z' || n >= 'A' && n <= 'Z';
		default:
			return false;
	}
}

bool Scaner::isDigitR(int r, Uint32 n)
{
	switch (r)
	{
	case 2:
		return n == '0' || n == '1';
	case 8:
		return n >= '0' && n <= '7';
	case 10:
		return n >= '0' && n <= '9';
	case 16:
		return (n >= '0' && n <= '9') || (n >= 'a' && n <= 'f') || (n >= 'A' && n <= 'F');
	default:
		return false;
	}
}

int Scaner::charValue(int r, Uint32 n)
{
	if (n <= '9') return (int)(n - '0');
	if (n >= 'a' && n <= 'f') return (int)(n - 'a' + 10);
	return (int)(n - 'A' + 10);
}

bool Scaner::scanInt(ustring* s, int r, double& v, bool ceil)
{
	Uint32 ch = curr();
	bool wasRes = isDigitR(r, ch);
	double rr = (double)r, x = (double)1.0;
	
	if (wasRes)
	{
		// Быстрая обработка для малых r
		if (r == 10)
		{
			while (ch >= '0' && ch <= '9')
			{
				if (s) s->add(ch);
				v = v * 10.0 + (ch - '0');
				x *= 10.0;
				next();
				ch = curr();
			}
		}
		else
		{
			while (isDigitR(r, ch))
			{
				if (s) s->add(ch);
				v = v * rr + charValue(r, ch);
				x *= rr;
				next();
				ch = curr();
			}
		}
		if (!ceil) v /= (x - 1E-12);
	}
	return wasRes;
}

bool Scaner::scanMiss()
{
	if (_pos >= _text_len) return false;
	
	Uint32 ch = _text_data[_pos];
	ustring s;
	int l = sEOLn.count(), p = 0, x = 0, y = 0, pp = _pos;
	bool lexMiss = this->lexMiss(), createLexems = this->createLexems();
	
	while (ch != chEOF)
	{
		// Быстрая проверка для пробелов
		if (ch > 32 && !(ch == '/' && _pos + 1 < _text_len && _text_data[_pos + 1] == '/') 
			//&& !(ch == '(' && _pos + 1 < _text_len && _text_data[_pos + 1] == '*')
			) 
			break;
		
		if (lexMiss)
		{
			p = _pos;
			x = _str;
			y = _row;
		}
		
		// Быстрая обработка пробелов
		while (ch != chEOF && ch <= 32)
		{
			// Проверка на перевод строки
			if (_pos + l <= _text_len)
			{
				bool is_eoln = true;
				for (int i = 0; i < l; i++)
				{
					if (_text_data[_pos + i] != sEOLn.data()[i])
					{
						is_eoln = false;
						break;
					}
				}
				
				if (is_eoln)
				{
					if (lexMiss && createLexems)
					{
						if (s.count())
						{
							Lexem* lx = new Lexem;
							lx->name(new ustring(s));
							lx->type(ltSpace);
							lx->pos(p);
							lx->str(x);
							lx->row(y);
							add(lx);
							s.clear();
						}
						Lexem* lx = new Lexem;
						lx->name(new ustring(sEOLn));
						lx->type(ltEOLn);
						lx->pos(_pos);
						lx->str(_str);
						lx->row(_row);
						add(lx);
					}
					_str++;
					_row = 1;
					_pos += l;
					if (lexMiss)
					{
						p = _pos;
						x = _str;
						y = _row;
					}
					if (_pos < _text_len) ch = _text_data[_pos]; else ch = chEOF;
					continue;
				}
			}
			
			if (lexMiss) s.add(ch);
			next();
			if (_pos < _text_len) ch = _text_data[_pos]; else ch = chEOF;
		}

		if (createLexems && lexMiss && s.count())
		{
			Lexem* lx = new Lexem;
			lx->name(new ustring(s));
			lx->type(ltSpace);
			lx->pos(p);
			lx->str(x);
			lx->row(y);
			add(lx);
			s.clear();
			p = _pos;
			x = _str;
			y = _row;
		}

		if (_pos + 1 < _text_len && ch == '/' && _text_data[_pos + 1] == '/')
		{
			if (lexMiss)
			{
				s.add(ch);
				s.add(_text_data[_pos + 1]);
			}
			next(2);
			if (_pos < _text_len) ch = _text_data[_pos]; else ch = chEOF;
			while (ch != chEOF)
			{
				if (_pos + l <= _text_len)
				{
					bool is_eoln = true;
					for (int i = 0; i < l; i++)
					{
						if (_text_data[_pos + i] != sEOLn.data()[i])
						{
							is_eoln = false;
							break;
						}
					}
					if (is_eoln) break;
				}
				if (lexMiss) s.add(ch);
				next();
				if (_pos < _text_len) ch = _text_data[_pos]; else ch = chEOF;
			}
		}

		if (createLexems && lexMiss && s.count())
		{
			Lexem* lx = new Lexem;
			lx->name(new ustring(s));
			lx->type(ltComment);
			lx->pos(p);
			lx->str(x);
			lx->row(y);
			add(lx);
			s.clear();
			p = _pos;
			x = _str;
			y = _row;
		}

		//if (_pos + 1 < _text_len && ch == '(' && _text_data[_pos + 1] == '*')
		//{
		//	if (lexMiss)
		//	{
		//		s.add(ch);
		//		s.add(_text_data[_pos + 1]);
		//	}
		//	next(2);
		//	if (_pos < _text_len)
		//	{
		//		ch = _text_data[_pos];
		//		Uint32 ch1 = _pos + 1 < _text_len ? _text_data[_pos + 1] : chEOF;
		//		while (ch1 != chEOF && (ch != '*' || ch1 != ')'))
		//		{
		//			if (lexMiss) s.add(ch);
		//			next();
		//			ch = ch1;
		//			ch1 = _pos + 1 < _text_len ? _text_data[_pos + 1] : chEOF;
		//		}
		//		if (ch1 != chEOF)
		//		{
		//			next(2);
		//			if (_pos < _text_len) ch = _text_data[_pos]; else ch = chEOF;
		//		}
		//		else
		//		{
		//			if (!ignoreErrors()) throw ScanerException(4);
		//			else if (createLexems && lexMiss && s.count())
		//			{
		//				Lexem* lx = new Lexem;
		//				lx->name(new ustring(s));
		//				lx->type(ltComment);
		//				lx->pos(p);
		//				lx->str(x);
		//				lx->row(y);
		//				add(lx);
		//				return false;
		//			}
		//		}
		//	}
		//}

		//if (createLexems && lexMiss && s.count())
		//{
		//	s.add('*');
		//	s.add(')');
		//	Lexem* lx = new Lexem;
		//	lx->name(new ustring(s));
		//	lx->type(ltComment);
		//	lx->pos(p);
		//	lx->str(x);
		//	lx->row(y);
		//	add(lx);
		//	s.clear();
		//	p = _pos;
		//	x = _str;
		//	y = _row;
		//}
		
		if (_pos < _text_len) ch = _text_data[_pos]; else ch = chEOF;
	}

	return pp != _pos;
}

NumRetVal Scaner::scanNumber(bool canFirstSlash)
{
	if (_pos >= _text_len) return NumRetVal(false, 0);
	
	int beg = _pos;

	Uint32 ch = _text_data[_pos];
	bool isChar = ch == '\\' && canFirstSlash;
	
	if (isChar)
	{
		if (_pos + 1 >= _text_len) return NumRetVal(false, 0);
		Uint32 ch1 = _text_data[_pos + 1];
		
		if (ch1 == '0')
		{
			if (_pos + 2 >= _text_len) return NumRetVal(false, 0);
			Uint32 ch2 = _text_data[_pos + 2];
			if (ch2 >= '0' && ch2 <= '7')
			{
				double cp = 0;
				next(2);
				scanInt(nullptr, 8, cp, true);
				return NumRetVal(true, cp);
			}
		}
		
		int t = mantissa(ch1);
		if (t && _pos + 2 < _text_len)
		{
			Uint32 ch2 = _text_data[_pos + 2];
			if (isDigit(ch1, ch2))
			{
				double cp = 0;
				next(2);
				scanInt(nullptr, t, cp, true);
				return NumRetVal(true, cp);
			}
		}
		
		next();
		if (_pos < _text_len)
		{
			ch = _text_data[_pos];
			if (ch >= '0' && ch <= '9')
			{
				double cp = 0;
				scanInt(nullptr, 10, cp, true);
				return NumRetVal(true, cp);
			}
			
			// Быстрая проверка специальных символов
			switch (ch)
			{
				case 'n': next(); return NumRetVal(true, (double)(Uint32)'\n');
				case 'r': next(); return NumRetVal(true, (double)(Uint32)'\r');
				case '\\': next(); return NumRetVal(true, (double)(Uint32)'\\');
				case 't': next(); return NumRetVal(true, (double)(Uint32)'\t');
				case '\'': next(); return NumRetVal(true, (double)(Uint32)'\'');
				case '\"': next(); return NumRetVal(true, (double)(Uint32)'\"');
				case 'b': next(); return NumRetVal(true, (double)(Uint32)'\b');
				case 'v': next(); return NumRetVal(true, (double)(Uint32)'\v');
				case 'f': next(); return NumRetVal(true, (double)(Uint32)'\f');
				case 'a': next(); return NumRetVal(true, (double)(Uint32)'\a');
				case '|': next(); return NumRetVal(true, (double)(Uint32)'|');
			}		
		}
		return NumRetVal(false, 0);
	}

	int pos = _pos, str = _str, row = _row;
	double cp = 0, fp = 0;
	int r = 10;
	bool wasDig = false;
	
	if (ch != '.')
	{
		if (_pos + 1 < _text_len)
		{
			Uint32 ch1 = _text_data[_pos + 1];
			if (ch == '0' && ch1 != '.' && ch1 != 'e' && ch1 != 'E')
			{
				r = 8;
				if (_pos + 2 < _text_len)
				{
					Uint32 ch2 = _text_data[_pos + 2];
					int t = mantissa(ch1);
					if (t && isDigit(ch1, ch2)) r = t;
				}
			}
			else if (ch < '0' || ch > '9') return NumRetVal(false, 0);
		}
		else if (ch < '0' || ch > '9') return NumRetVal(false, 0);
		
		ustring ss;
		scanInt(&ss, r, cp, true);
		wasDig = true;
	}

	if (_pos < _text_len)
	{
		ch = _text_data[_pos];
		if (ch == '.' && _pos + 1 < _text_len)
		{
			Uint32 ch1 = _text_data[_pos + 1];
			if (isDigitR(r, ch1))
			{
				ustring ss;
				ss.add(ch);
				next();
				scanInt(&ss, r, fp, false);
				wasDig = true;
			}
		}
	}

	if (wasDig)
	{
		double val = cp + fp;
		
		if (_pos < _text_len)
		{
			ch = _text_data[_pos];
			r = mantissa(ch);
			if (r != 0 && _pos + 1 < _text_len)
			{
				Uint32 ch1 = _text_data[_pos + 1];
				Uint32 ch2 = _pos + 2 < _text_len ? _text_data[_pos + 2] : chEOF;
				double sign = 1, mp = 0;
				bool isSign = ch1 == '+' || ch1 == '-';
				
				if (isDigitR(r, ch1) || (isSign && isDigitR(r, ch2)))
				{
					next();
					if (ch1 == '-') sign = -1;
					if (isSign) next();
					scanInt(nullptr, r, mp, true);
					val *= pow(r, mp * sign);
				}
			}
		}

		if (createLexems())
		{
			Lexem* l = new Lexem;
			if (val > 999999999)
			{
				int i = 10;
			}
			numberFormat(val, 10, false, 6, -1e308, 1e308);
			l->name(_text->nsubstr(pos, _pos - beg));
			l->type(ltNumber);
			l->pos(pos);
			l->str(str);
			l->row(row);
			l->dvalue(val);
			add(l);
		}

		return NumRetVal(true, val);
	}

	return NumRetVal(false, 0);
}

bool Scaner::scanString()
{
	if (_pos >= _text_len) return false;
	
	Uint32 first = _text_data[_pos];
	if (first != '\'' && first != '\"') return false;
	
	int pos = _pos, str = _str, row = _row;
	ustring* s = new ustring;
	ustring* v = new ustring;
	s->add(first);
	next();
	
	int eoln_len = sEOLn.count();
	const Uint32* eoln_data = sEOLn.data();
	
	while (_pos < _text_len)
	{
		Uint32 ch = _text_data[_pos];
		if (ch == first)
		{
			s->add(ch);
			next();
			break;
		}
		
		if (ch == chEOF) break;
		
		s->add(ch);
		
		if (ch == '|' && multiStrings())
		{
			next();
			if (_pos < _text_len)
			{
				ch = _text_data[_pos];
				bool addEOLn = true;
				if (ch == '|')
				{
					s->add(ch);
					addEOLn = false;
					next();
					if (_pos < _text_len)
						ch = _text_data[_pos];
				}
				while (_pos < _text_len && ch != first)
				{
					// Быстрая проверка на EOLn
					if (_pos + eoln_len <= _text_len)
					{
						bool is_eoln = true;
						for (int i = 0; i < eoln_len; i++)
						{
							if (_text_data[_pos + i] != eoln_data[i])
							{
								is_eoln = false;
								break;
							}
						}
						if (is_eoln)
						{
							_str++;
							_row = 1;
							*s += sEOLn;
							if (addEOLn) *v += sEOLn;
							_pos += eoln_len;
							break;
						}
					}
					s->add(ch);
					v->add(ch);
					next();
					if (_pos < _text_len) ch = _text_data[_pos];
				}
			}
		}
		else if (ch == '\\')
		{
			int p = _pos;
			auto res = scanNumber(true);
			if (!res)
			{
				if (!ignoreErrors())
				{
					tagFree(s);
					tagFree(v);
					throw ScanerException(3);
				}
				else
				{
					s->add(ch);
					v->add(ch);
					next();
					continue;
				}
			}
			// Добавляем исходное представление escape-последовательности
			if (p < _text_len) for (int i = p; i < _pos; i++) s->add(_text_data[i]);
			v->add((Uint32)(double)res);
		}
		else
		{
			v->add(ch);
			next();
		}
	}
	
	if (_pos >= _text_len && first != chEOF)
	{
		if (!ignoreErrors())
		{
			tagFree(s);
			tagFree(v);
			throw ScanerException(first == '\'' ? 1 : 2);
		}
	}

	if (createLexems())
	{
		Lexem* lex = new Lexem;
		lex->name(s);
		lex->type(ltString);
		lex->pos(pos);
		lex->str(str);
		lex->row(row);
		lex->svalue(v);
		add(lex);
	}
	
	return true;
}

bool Scaner::scanIdent()
{
	if (_pos >= _text_len) return false;

	Uint32 ch = _text_data[_pos];
	// Используем стандартную функцию для проверки букв Unicode
	if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
		(ch >= L'а' && ch <= L'я') || (ch >= L'А' && ch <= L'Я') ||
		ch == '_' || ch == L'ё' || ch == L'Ё')) return false;

	int pos = _pos, str = _str, row = _row;
	ustring* s = new ustring;
	s->add(ch);
	next();

	while (_pos < _text_len)
	{
		ch = _text_data[_pos];
		// Проверяем буквы, цифры и подчеркивание
		if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
			(ch >= L'а' && ch <= L'я') || (ch >= L'А' && ch <= L'Я') ||
			(ch >= L'0' && ch <= L'9') || ch == '_' || ch == L'ё' || ch == L'Ё')) break;

		s->add(ch);
		next();
	}

	if (createLexems())
	{
		Lexem* lex = new Lexem;
		lex->name(s);
		lex->type(ltIdent);
		lex->pos(pos);
		lex->str(str);
		lex->row(row);
		add(lex);
	}

	return true;
}

bool Scaner::scanOper()
{
	if (_pos >= _text_len) return false;
	
	Uint32 ch = _text_data[_pos];
	// Быстрая проверка по первому символу
	if (_firstOpersChars.find(ch) < 0) return false;
	
	int pos = _pos, str = _str, row = _row;
	ustring* found = nullptr;
	int found_len = 0;
	
	// Оптимизация: кэширование данных операторов
	for (int i = 0, c = _opers.count(); i < c; i++)
	{
		ustring* o = _opers.at(i);
		int o_len = o->count();
		if (o_len > found_len && _pos + o_len <= _text_len)
		{
			bool match = true;
			const Uint32* o_data = o->data();
			for (int j = 0; j < o_len; j++)
			{
				if (_text_data[_pos + j] != o_data[j])
				{
					match = false;
					break;
				}
			}
			if (match)
			{
				found = o;
				found_len = o_len;
			}
		}
	}
	
	if (found)
	{
		_pos += found_len;
		_row += found_len;
		
		if (createLexems())
		{
			Lexem* lex = new Lexem;
			lex->name(new ustring(*found));
			lex->type(ltOper);
			lex->pos(pos);
			lex->str(str);
			lex->row(row);
			add(lex);
		}
		return true;
	}
	return false;
}

bool Scaner::scan()
{
	if (states()) states()->clear();
	error(0);
	pos(0);
	str(1);
	row(1);
	bool ii = ignoreErrors();
	try
	{
		while (_pos < _text_len)
		{
			scanMiss();
			if (!scanOper() && !scanNumber() && !scanIdent() && !scanString())
			{
				if (!ii || _pos >= _text_len) break;
				else next();
			}
		}
		if (!ii && _pos < _text_len) throw ScanerException(5);
	}
	catch (ScanerException e)
	{
		error(e.code());
		return false;
	}
	return true;
}

ustring Scaner::print(int t)
{
	ustring space;
	space.count(t * tabSpaceCount);

	if (error())
		return space + "scaner { error: \"" + *errorStr() + "\"};";

	int c = count();

	if (!c) return space + "scaner { };";

	ustring tab;
	tab.count(tabSpaceCount);

	ustring res = space + "scaner" + sEOLn +
		space + "{" + sEOLn +
		space + tab + "this" + sEOLn +
		space + tab + "[" + sEOLn;

	for (int i = 0; i < c; i++) res += at(i)->print(t + 2) + sEOLn;

	res += space + tab + "];" + sEOLn + space + "};";
	return res;
}

Lexem* Scaner::lexemAtPos(int target_pos) const
{
	// Проверка граничных случаев
	int lexem_count = count();
	if (lexem_count == 0 || target_pos < 0) return nullptr;

	// Получаем первую и последнюю лексему для быстрой проверки
	Lexem* first_lexem = at(0);
	Lexem* last_lexem = at(lexem_count - 1);

	// Проверка: позиция до первой лексемы
	if (target_pos < first_lexem->pos()) return nullptr;

	// Проверка: позиция после последней лексемы
	int last_lexem_end = last_lexem->pos() + last_lexem->name()->count();
	if (target_pos >= last_lexem_end) return nullptr;

	// Бинарный поиск лексемы
	int low = 0;
	int high = lexem_count - 1;

	while (low <= high)
	{
		int mid = (low + high) / 2;
		Lexem* mid_lexem = at(mid);

		if (target_pos < mid_lexem->pos())
		{
			// Искомая позиция левее текущей лексемы
			high = mid - 1;
		}
		else
		{
			// Проверяем, не следующая ли лексема начинается раньше или в той же позиции
			if (mid < lexem_count - 1)
			{
				Lexem* next_lexem = at(mid + 1);
				if (target_pos >= next_lexem->pos())
				{
					// Искомая позиция в следующей лексеме или дальше
					low = mid + 1;
					continue;
				}
			}

			// Нашли кандидата: target_pos >= mid_lexem->pos() 
			// и target_pos < next_lexem->pos() (если next_lexem существует)
			// Проверяем, попадает ли позиция внутрь лексемы
			int lexem_start = mid_lexem->pos();
			int lexem_length = mid_lexem->name()->count();

			if (target_pos < lexem_start + lexem_length)
			{
				return mid_lexem;
			}
			else
			{
				// Позиция находится в промежутке между лексемами
				return nullptr;
			}
		}
	}

	// Не нашли лексему (позиция между лексемами)
	return nullptr;
}

LexType Scaner::lexemTypeAtPos(int target_pos) const
{
	Lexem* lexem = lexemAtPos(target_pos);
	if (lexem) return lexem->type();

	//// Определяем, является ли позиция пробелом/разделителем
	//if (!_text || target_pos < 0 || target_pos >= _text->count())
	//{
	//	return ltNone;
	//}

	//Uint32 ch = _text->data()[target_pos];
	//if (ch <= 32)
	//{
	//	return ltSpace;
	//}

	return ltNone;
}

Scaner globalNumberScaner;

bool addOpersToGlobalNumberScaner()
{
	globalNumberScaner.addOper(new ustring("+"));
	globalNumberScaner.addOper(new ustring("-"));
	globalNumberScaner.createLexems(false);
	return true;
}

bool addOpersToGlobalNumberScanerResult = addOpersToGlobalNumberScaner();

NumRetVal scanNumber(ustring* text)
{
	try
	{
		if (!text) return NumRetVal(false, 0);
		globalNumberScaner.text(text);
		globalNumberScaner.scanMiss();
		Uint32 ch = globalNumberScaner.curr();
		if (ch == '+' || ch == '-')
		{
			globalNumberScaner.next();
			globalNumberScaner.scanMiss();
		}
		NumRetVal res = globalNumberScaner.scanNumber();
		if (!res) return res;
		globalNumberScaner.scanMiss();
		if (globalNumberScaner.curr() != chEOF) return NumRetVal(false, 0);
		if (ch == '-') res.val = -res.val;
		return res;
	}
	catch (ScanerException e)
	{
		return NumRetVal(false, 0);
	}
	
}

NumRetVal scanNumber(Lines* text)
{
	if (!text) return NumRetVal(false, 0);
	return scanNumber(text->njoin(sEOLn));
}

#endif
