#ifndef Scaner_hpp
#define Scaner_hpp

#include "Tools.hpp"

enum LexType { ltNone, ltSpace, ltEOLn, ltComment, ltString, ltNumber, ltIdent, ltOper };

ustring lexTypeStr(LexType lt);

class Lexem : public Linked
{
protected:
	VPROPL(ustring*, name);
	VPROP(double, dvalue);
	VPROPL(ustring*, svalue);
	VPROP(int, str);
	VPROP(int, row);
	VPROP(int, pos);
	VPROP(LexType, type);
public:
	Lexem();
	virtual void init(Lexem& l, bool copy);
	Lexem(Lexem& l);
	virtual ~Lexem();
	Lexem& operator = (Lexem& l) { init(l, true); return *this; }
	virtual ustring print(int t);
};

Uint32 chEOF = 0;

class State : public Linked
{
public:
	VPROP(int, error);
	VPROP(int, pos);
	VPROP(int, str);
	VPROP(int, row);
	VPROP(int, count);
public:
	State(int p, int s, int r, int c, int e);
	State()
	{
		_error = 0;
		_pos = -1;
		_str = 0;
		_row = 0;
		_count = 0;
	}
};

struct NumRetVal
{
	bool res;
	double val;
	NumRetVal(bool r = false, double v = 0) 
	{
		res = r;
		val = v;
	}
	NumRetVal(NumRetVal& rv)
	{
		res = rv.res;
		val = rv.val;
	}
	explicit operator bool() { return res; }
	explicit operator double() { return val; }
};

#define STATES Array<State*, false, false, true, true, false, false>
CLASSDEF(States, STATES)

TextLines Messages;

int addMessage(const char* s);
bool addScanerMessages();

extern bool resAddScanerMessages;

class ScanerException : public std::exception, public Linked
{
public:
	VPROP(int, code);
public:
	ScanerException(int code = -1) { _code = code; }
};

#define SCANER Array<Lexem*, false, false, true, true, false, false>
CLASSDEF(ScanerArray, SCANER)

class Scaner : public ScanerArray
{
protected:
	VPROPL(States*, states);
	VPROP(bool, lexMiss);
	VPROP(int, pos);
	VPROP(int, str);
	VPROP(int, row);
	VPROP(int, error);
	VPROP(bool, createLexems);
	VPROP(bool, ignoreErrors);
	VPROP(bool, multiStrings);

	ustring* _text;
	const Uint32* _text_data;
	int _text_len;
	Lines _opers;
	ustring _firstOpersChars;
	bool _firstOpersChars_valid;
	
public:
	virtual void addOper(ustring* s);
	virtual void delOper(ustring& s);
	virtual void text(ustring* text);
	virtual void text(Lines* text);
	virtual ustring* text() { return _text; }
	Scaner(ustring* t = nullptr, bool cl = true);
	Scaner(Lines* l, bool cl);
	virtual ~Scaner();
	virtual void pushState();
	virtual void popState();
	virtual Uint32 curr(int dc = 0);
	virtual void next(int dc = 1);
	virtual int mantissa(Uint32 m);
	virtual bool isDigit(Uint32 m, Uint32 n);
	virtual bool isDigitR(int r, Uint32 n);
	virtual int charValue(int r, Uint32 n);
	virtual bool scanInt(ustring* s, int r, double& v, bool ceil);
	virtual bool scanMiss();
	virtual NumRetVal scanNumber(bool canFirstSlash = false);
	virtual bool scanString();
	virtual bool scanIdent();
	virtual bool scanOper();
	virtual bool scan();
	virtual ustring* errorStr() { return Messages.at(error()); }
	virtual ustring print(int t);
	virtual Lexem* lexemAtPos(int target_pos) const;
	virtual LexType lexemTypeAtPos(int target_pos) const;
};

double round(double value, int decimalPlaces, bool makeRound);
ustring numberFormat(double value, int radix, bool normalMode, int afterCount, double min, double max);

NumRetVal scanNumber(ustring* text);
NumRetVal scanNumber(Lines* text);

Scaner globalEditScaner;
static bool addOpersToGlobalEditScaner()
{
	globalEditScaner.addOper(new ustring("+"));
	globalEditScaner.addOper(new ustring("-"));
	globalEditScaner.addOper(new ustring("*"));
	globalEditScaner.addOper(new ustring("/"));
	globalEditScaner.addOper(new ustring("%"));
	globalEditScaner.addOper(new ustring("="));
	globalEditScaner.addOper(new ustring("~"));
	globalEditScaner.addOper(new ustring("`"));
	globalEditScaner.addOper(new ustring("!"));
	globalEditScaner.addOper(new ustring("@"));
	globalEditScaner.addOper(new ustring("#"));
	globalEditScaner.addOper(new ustring("№"));
	globalEditScaner.addOper(new ustring("$"));
	globalEditScaner.addOper(new ustring(";"));
	globalEditScaner.addOper(new ustring("."));
	globalEditScaner.addOper(new ustring(":"));
	globalEditScaner.addOper(new ustring("^"));
	globalEditScaner.addOper(new ustring("&"));
	globalEditScaner.addOper(new ustring("?"));
	globalEditScaner.addOper(new ustring("("));
	globalEditScaner.addOper(new ustring(")"));
	globalEditScaner.addOper(new ustring("["));
	globalEditScaner.addOper(new ustring("]"));
	globalEditScaner.addOper(new ustring("{"));
	globalEditScaner.addOper(new ustring("}"));
	globalEditScaner.addOper(new ustring("|"));
	globalEditScaner.addOper(new ustring("\\"));
	globalEditScaner.addOper(new ustring(">"));
	globalEditScaner.addOper(new ustring("<"));
	globalEditScaner.ignoreErrors(true);
	return true;
}
bool addOpersToGlobalEditScanerResult = addOpersToGlobalEditScaner();

#include "Value.hpp"
#include "Scaner.cpp"

#endif
