#pragma once

#include <string>
#include <cstdint>
#include <limits>
#include <cmath>
#include <concepts>
typedef unsigned char byte;

enum PointPosition
{
	ppNone,
	ppLeft,
	ppRight,
	ppTop,
	ppBottom,
	ppLeftTop,
	ppRightTop,
	ppLeftBottom,
	ppRightBottom,
	ppServiceLeft,
	ppServiceRight,
	ppServiceTop,
	ppServiceBottom,
	ppSelect,
	ppMove
};

struct PointPositionValue
{
	PointPosition pointPosition;
	float x, y;
};

float MAX_FLOAT = std::numeric_limits<float>::max();

#define CMP1GL(a, b) (*(char*)&(a) > *(char*)&(b) ? 1 : -1)
#define CMP2GL(a, b) (*(Uint16*)&(a) > *(Uint16*)&(b) ? 1 : -1)
#define CMP4GL(a, b) (*(Uint32*)&(a) > *(Uint32*)&(b) ? 1 : -1)
#define CMP8GL(a, b) (*(Uint64*)&(a) > *(Uint64*)&(b) ? 1 : -1)
#define PCMP8GL(a, b) ((Uint64)(a) > (Uint64)(b) ? 1 : -1)
#define CMP1(a, b) (*(unsigned char*)&(a) == *(unsigned char*)&(b) ? 0 : *(unsigned char*)&(a) > *(unsigned char*)&(b) ? 1 : -1);
#define CMP2(a, b) (*(Uint16*)&(a) == *(Uint16*)&(b) ? 0 : *(Uint16*)&(a) > *(Uint16*)&(b) ? 1 : -1);
#define CMP4(a, b) (*(Uint32*)&(a) == *(Uint32*)&(b) ? 0 : *(Uint32*)&(a) > *(Uint32*)&(b) ? 1 : -1);
#define CMP8(a, b) (*(Uint64*)&(a) == *(Uint64*)&(b) ? 0 : *(Uint64*)&(a) > *(Uint64*)&(b) ? 1 : -1);
#define PCMP8(a, b) ((Uint64)(a) == (Uint64)(b) ? 0 : (Uint64)(a) > (Uint64)(b) ? 1 : -1);

inline void xchg(int& a, int& b) { int c = a; a = b; b = c; }

const int minPage = 8;

int tabSpaceCount = 4;

using std::string;
typedef std::uint16_t Uint16;
typedef std::int16_t Int16;
typedef std::uint32_t Uint32;
typedef std::int32_t Int32;
typedef std::uint64_t Uint64;
typedef std::int64_t Int64;
typedef std::basic_string<Uint32> std_ustring;

void tagLink(const void* tag);
void tagClear(void* tag);
void tagFree(const void* tag);
void tagSet(void* dst, void* src);

struct RGBAColor
{
	byte r, g, b, a;

	RGBAColor() { init(); }
	RGBAColor(byte r, byte g, byte b, byte a = 255) { init(r, g, b, a); }
	RGBAColor(const RGBAColor& c) { init(c); }
	RGBAColor(int cc) { init(cc); }
	
	int asInt() const 
	{ 
		uint32_t res = (uint32_t)a; 
		res <<= 8; 
		res += (uint32_t)b; 
		res <<= 8; 
		res += (uint32_t)g; 
		res <<= 8; 
		res += (uint32_t)r; 
		return (int)res; 
	}

	explicit operator int() const { return asInt(); }

	void init(int cc) 
	{ 
		uint32_t c = (uint32_t)cc; 
		r = (byte)c; 
		c >>= 8; 
		g = (byte)c; 
		c >>= 8; 
		b = (byte)c; 
		c >>= 8; 
		a = (byte)c; 
	}
	void init(byte r, byte g, byte b, byte a = 255) { this->r = r; this->g = g; this->b = b; this->a = a; }
	void init() { r = g = b = 0; a = 255; }
	void init(const RGBAColor& c) { a = c.a; b = c.b; r = c.r; g = c.g; }

	bool isEqual(const RGBAColor& x) const { return r == x.r && g == x.g && b == x.b && a == x.a; }
	bool isEqual(int x) const { return asInt() == x; }

	RGBAColor& operator = (const RGBAColor& a) { init(a); return *this; }
	RGBAColor& operator = (int a) { init(a); return *this; }

	RGBAColor& operator *= (float k) { r = (byte)(r * k); g = (byte)(g * k); b = (byte)(b * k); return *this; }
	RGBAColor operator * (float k) { return RGBAColor((byte)(r * k), (byte)(g * k), (byte)(b * k), a); }

	friend bool operator == (const RGBAColor& a, const RGBAColor& b) { return a.isEqual(b); }
	friend bool operator != (const RGBAColor& a, const RGBAColor& b) { return !a.isEqual(b); }
};

template<typename T>struct TVector2
{
	T x, y;
	TVector2() { x = y = 0; }
	TVector2(T a) { x = y = a; }
	TVector2(T a, T b)
	{
		x = a;
		y = b;
	}
	TVector2(const TVector2<T>& a) { x = a.x; y = a.y; }

	// Операторы сравнения как friend
	friend bool operator == (const TVector2<T>& a, const TVector2<T>& b) { return a.x == b.x && a.y == b.y; }
	friend bool operator != (const TVector2<T>& a, const TVector2<T>& b) { return a.x != b.x || a.y != b.y; }
	friend bool operator > (const TVector2<T>& a, const TVector2<T>& b) { return a.x > b.x && a.y > b.y; }
	friend bool operator < (const TVector2<T>& a, const TVector2<T>& b) { return a.x < b.x || a.y < b.y; }
	friend bool operator >= (const TVector2<T>& a, const TVector2<T>& b) { return a.x >= b.x && a.y >= b.y; }
	friend bool operator <= (const TVector2<T>& a, const TVector2<T>& b) { return a.x <= b.x || a.y <= b.y; }

	friend bool operator == (const TVector2<T>& a, T b) { return a.x == b && a.y == b; }
	friend bool operator != (const TVector2<T>& a, T b) { return a.x != b || a.y != b; }
	friend bool operator > (const TVector2<T>& a, T b) { return a.x > b && a.y > b; }
	friend bool operator < (const TVector2<T>& a, T b) { return a.x < b || a.y < b; }
	friend bool operator >= (const TVector2<T>& a, T b) { return a.x >= b && a.y >= b; }
	friend bool operator <= (const TVector2<T>& a, T b) { return a.x <= b || a.y <= b; }

	friend bool operator == (T b, const TVector2<T>& a) { return a.x == b && a.y == b; }
	friend bool operator != (T b, const TVector2<T>& a) { return a.x != b || a.y != b; }
	friend bool operator > (T b, const TVector2<T>& a) { return a.x < b && a.y < b; }
	friend bool operator < (T b, const TVector2<T>& a) { return a.x > b || a.y > b; }
	friend bool operator >= (T b, const TVector2<T>& a) { return a.x <= b && a.y <= b; }
	friend bool operator <= (T b, const TVector2<T>& a) { return a.x >= b || a.y >= b; }

	TVector2<T>& operator =(const TVector2<T>& a) { x = a.x; y = a.y; return *this; }
	TVector2<T>& operator =(const T& a)
	{
		x = a;
		y = a;
		return *this;
	}

	TVector2<T> operator +() const { return TVector2<T>(x, y); }
	TVector2<T> operator -() const { return TVector2<T>(-x, -y); }

	// Бинарные операторы как friend функции
	friend TVector2<T> operator +(const TVector2<T>& a, const TVector2<T>& b) { return TVector2<T>(a.x + b.x, a.y + b.y); }
	friend TVector2<T> operator -(const TVector2<T>& a, const TVector2<T>& b) { return TVector2<T>(a.x - b.x, a.y - b.y); }
	friend TVector2<T> operator *(const TVector2<T>& a, const TVector2<T>& b) { return TVector2<T>(a.x * b.x, a.y * b.y); }
	friend TVector2<T> operator /(const TVector2<T>& a, const TVector2<T>& b) { return TVector2<T>(a.x / b.x, a.y / b.y); }

	friend TVector2<T> operator +(const TVector2<T>& a, T b) { return TVector2<T>(a.x + b, a.y + b); }
	friend TVector2<T> operator -(const TVector2<T>& a, T b) { return TVector2<T>(a.x - b, a.y - b); }
	friend TVector2<T> operator *(const TVector2<T>& a, T b) { return TVector2<T>(a.x * b, a.y * b); }
	friend TVector2<T> operator /(const TVector2<T>& a, T b) { return TVector2<T>(a.x / b, a.y / b); }

	// Оператор % для целочисленных типов
	template<typename U = T> requires std::integral<U>
	friend TVector2<T> operator %(const TVector2<T>& a, const TVector2<T>& b) { return TVector2<T>(a.x % b.x, a.y % b.y); }

	// Оператор % для типов с плавающей точкой через fmod
	template<typename U = T> requires std::floating_point<U>
	friend TVector2<T> operator %(const TVector2<T>& a, const TVector2<T>& b) { return TVector2<T>(std::fmod(a.x, b.x), std::fmod(a.y, b.y)); }

	// Оператор % со скаляром для целочисленных типов
	template<typename U = T> requires std::integral<U>
	friend TVector2<T> operator %(const TVector2<T>& a, T b) { return TVector2<T>(a.x % b, a.y % b); }

	// Оператор % со скаляром для типов с плавающей точкой
	template<typename U = T> requires std::floating_point<U>
	friend TVector2<T> operator %(const TVector2<T>& a, T b) { return TVector2<T>(std::fmod(a.x, b), std::fmod(a.y, b)); }

	TVector2<T>& operator +=(const TVector2<T>& v)
	{
		x += v.x;
		y += v.y;
		return *this;
	}
	TVector2<T>& operator -=(const TVector2<T>& v)
	{
		x -= v.x;
		y -= v.y;
		return *this;
	}
	TVector2<T>& operator +=(T a)
	{
		x += a;
		y += a;
		return *this;
	}
	TVector2<T>& operator -=(T a)
	{
		x -= a;
		y -= a;
		return *this;
	}
	TVector2<T>& operator *=(const TVector2<T>& v)
	{
		x *= v.x;
		y *= v.y;
		return *this;
	}
	TVector2<T>& operator /=(const TVector2<T>& v)
	{
		x /= v.x;
		y /= v.y;
		return *this;
	}
	TVector2<T>& operator *=(T a)
	{
		x *= a;
		y *= a;
		return *this;
	}
	TVector2<T>& operator /=(T a)
	{
		x /= a;
		y /= a;
		return *this;
	}

	// Операторы %= для целочисленных типов
	template<typename U = T> requires std::integral<U>
	TVector2<T>& operator %=(const TVector2<T>& v)
	{
		x %= v.x;
		y %= v.y;
		return *this;
	}

	template<typename U = T> requires std::integral<U>
	TVector2<T>& operator %=(T a)
	{
		x %= a;
		y %= a;
		return *this;
	}

	// Операторы %= для типов с плавающей точкой
	template<typename U = T> requires std::floating_point<U>
	TVector2<T>& operator %=(const TVector2<T>& v)
	{
		x = std::fmod(x, v.x);
		y = std::fmod(y, v.y);
		return *this;
	}

	template<typename U = T> requires std::floating_point<U>
	TVector2<T>& operator %=(T a)
	{
		x = std::fmod(x, a);
		y = std::fmod(y, a);
		return *this;
	}
};

typedef TVector2<int> Vector2I;
typedef TVector2<float> Vector2F;

static Vector2F koeff2(const Vector2F& p0, const Vector2F& p1)
{
	Vector2F r;
	r.x = (p0.y - p1.y) / (p0.x - p1.x);
	r.y = p0.y - r.x * p0.x;
	return r;
}

inline void xchg(Vector2I& a, Vector2I& b) { Vector2I c = a; a = b; b = c; }
inline void xchg(Vector2F& a, Vector2F& b) { Vector2F c = a; a = b; b = c; }

inline float dist2(const Vector2F& a, const Vector2F& b) { float x = b.x - a.x, y = b.y - a.y; return x * x + y * y; }
inline int dist2(const Vector2I& a, const Vector2I& b) { int x = b.x - a.x, y = b.y - a.y; return x * x + y * y; }
inline float sign(float x) { return x > 0.0f ? 1.0f : x == 0.0f ? 0.0f : -1.0f; }

template<typename T> union RectT
{
	struct { TVector2<T> a, b; };
	struct { T x0, y0, x1, y1; };

	RectT() { x0 = y0 = x1 = y1 = 0; }
	RectT(const TVector2<T>& aa, const TVector2<T>& bb) { a = aa; b = bb; }
	RectT(T ax, T ay, T bx, T by) { x0 = ax; y0 = ay; x1 = bx; y1 = by; }
	RectT(const RectT<T>& r) { x0 = r.x0; y0 = r.y0; x1 = r.x1; y1 = r.y1; }

	T w() const { return x1 - x0 + 1; }
	T h() const { return y1 - y0 + 1; }
	void w(T a) { x1 = x0 + a - 1; }
	void h(T a) { y1 = y0 + a - 1; }

	TVector2<T> dxy() const { return TVector2<T>(x1 - x0, y1 - y0); }
	TVector2<T> s() const { return TVector2<T>(x1 - x0 + 1, y1 - y0 + 1); }
	void s(const TVector2<T>& a) { x1 = x0 + a.x - 1; y1 = y0 + a.y - 1; }
	bool eqs(const RectT<T>& r) const { return x1 - x0 == r.x1 - r.x0 && y1 - y0 == r.y1 - r.y0; }

	bool isMove(const RectT<T>& r) const { return (x0 != r.x0 || y0 != r.y0) && x1 - x0 == r.x1 - r.x0 && y1 - y0 == r.y1 - r.y0; }
	bool isResize(const RectT<T>& r) const { return x1 - x0 != r.x1 - r.x0 || y1 - y0 != r.y1 - r.y0; }

	RectT<T> inSet(T i) const { return RectT<T>(x0 + i, y0 + i, x1 - i, y1 - i); }
	RectT<T> inSet(const TVector2<T>& v) const { return RectT<T>(x0 + v.x, y0 + v.y, x1 - v.x, y1 - v.y); }
	RectT<T> inSet(const RectT<T>& g) const { return RectT<T>(x0 + g.x0, y0 + g.y0, x1 - g.x1, y1 - g.y1); }
	RectT<T> inSet(T a, T b) const { return RectT<T>(x0 + a, y0 + b, x1 - a, y1 - b); }
	RectT<T> inSet(T a, T b, T c, T d) const { return RectT<T>(x0 + a, y0 + b, x1 - c, y1 - d); }

	bool in(const TVector2<T>& p) const { return p.x >= a.x && p.x <= b.x && p.y >= a.y && p.y <= b.y; }
	RectT<T> norm() { return RectT<T>(std::min(x0, x1), std::min(y0, y1), std::max(x0, x1), std::max(y0, y1)); }

	RectT<T>& operator &=(const RectT<T>& g)
	{
		x0 = std::max(x0, g.x0);
		y0 = std::max(y0, g.y0);
		x1 = std::min(x1, g.x1);
		y1 = std::min(y1, g.y1);
		return *this;
	}
	RectT<T>& operator |=(const RectT<T>& g)
	{
		x0 = std::min(x0, g.x0);
		y0 = std::min(y0, g.y0);
		x1 = std::max(x1, g.x1);
		y1 = std::max(y1, g.y1);
		return *this;
	}

	RectT<T>& operator =(const RectT<T>& x) { a = x.a; b = x.b; return *this; }
	RectT<T> operator +() { return *this; }
	RectT<T> operator -() { return RectT<T>(-x0, -y0, -x1, -y1); }
	bool operator !() const { return x0 > x1 || y0 > y1; }

	// Операторы сравнения как friend
	friend bool operator ==(const RectT<T>& a, const RectT<T>& b) { return a.x0 == b.x0 && a.y0 == b.y0 && a.x1 == b.x1 && a.y1 == b.y1; }
	friend bool operator !=(const RectT<T>& a, const RectT<T>& b) { return a.x0 != b.x0 || a.y0 != b.y0 || a.x1 != b.x1 || a.y1 != b.y1; }

	// Бинарные операторы как friend
	friend RectT<T> operator +(const RectT<T>& a, const RectT<T>& b) { return RectT<T>(a.x0 + b.x0, a.y0 + b.y0, a.x1 + b.x1, a.y1 + b.y1); }
	friend RectT<T> operator -(const RectT<T>& a, const RectT<T>& b) { return RectT<T>(a.x0 - b.x0, a.y0 - b.y0, a.x1 - b.x1, a.y1 - b.y1); }

	friend RectT<T> operator +(const RectT<T>& r, const TVector2<T>& v) 
	{ 
		if (&r.a == &v) return r + TVector2<T>(v);
		return RectT<T>(r.a + v, r.b + v); 
	}
	friend RectT<T> operator -(const RectT<T>& r, const TVector2<T>& v) 
	{ 
		if (&r.a == &v) return r - TVector2<T>(v);
		return RectT<T>(r.a - v, r.b - v);
	}
	friend RectT<T> operator *(const RectT<T>& r, const TVector2<T>& v) 
	{ 
		if (&r.a == &v) return r * TVector2<T>(v);
		return RectT<T>(r.a * v, r.b * v);
	}
	friend RectT<T> operator /(const RectT<T>& r, const TVector2<T>& v) 
	{ 
		if (&r.a == &v) return r / TVector2<T>(v);
		return RectT<T>(r.a / v, r.b / v);
	}
	friend RectT<T> operator &(const RectT<T>& r, const TVector2<T>& v) 
	{ 
		if (&r.a == &v) return r & TVector2<T>(v);
		return RectT<T>(r.a + v, r.b - v);
	}
	friend RectT<T> operator |(const RectT<T>& r, const TVector2<T>& v) 
	{ 
		if (&r.a == &v) return r | TVector2<T>(v);
		return RectT<T>(r.a - v, r.b + v);
	}

	friend RectT<T> operator +(const RectT<T>& r, T x) { return RectT<T>(r.x0 + x, r.y0 + x, r.x1 + x, r.y1 + x); }
	friend RectT<T> operator -(const RectT<T>& r, T x) { return RectT<T>(r.x0 - x, r.y0 - x, r.x1 - x, r.y1 - x); }
	friend RectT<T> operator *(const RectT<T>& r, T x) { return RectT<T>(r.x0 * x, r.y0 * x, r.x1 * x, r.y1 * x); }
	friend RectT<T> operator /(const RectT<T>& r, T x) { return RectT<T>(r.x0 / x, r.y0 / x, r.x1 / x, r.y1 / x); }
	friend RectT<T> operator &(const RectT<T>& r, T x) { return RectT<T>(r.x0 + x, r.y0 + x, r.x1 - x, r.y1 - x); }
	friend RectT<T> operator |(const RectT<T>& r, T x) { return RectT<T>(r.x0 - x, r.y0 - x, r.x1 + x, r.y1 + x); }

	// Оператор % для целочисленных типов
	template<typename U = T> requires std::integral<U>
	friend RectT<T> operator %(const RectT<T>& r, const TVector2<T>& v) { return RectT<T>(r.a % v, r.b % v); }

	template<typename U = T> requires std::integral<U>
	friend RectT<T> operator %(const RectT<T>& r, T x) { return RectT<T>(r.x0 % x, r.y0 % x, r.x1 % x, r.y1 % x); }

	// Оператор % для типов с плавающей точкой
	template<typename U = T> requires std::floating_point<U>
	friend RectT<T> operator %(const RectT<T>& r, const TVector2<T>& v) 
	{
		return RectT<T>(
			TVector2<T>(std::fmod(r.a.x, v.x), std::fmod(r.a.y, v.y)),
			TVector2<T>(std::fmod(r.b.x, v.x), std::fmod(r.b.y, v.y))
		);
	}

	template<typename U = T> requires std::floating_point<U>
	friend RectT<T> operator %(const RectT<T>& r, T x) {
		return RectT<T>(
			std::fmod(r.x0, x),
			std::fmod(r.y0, x),
			std::fmod(r.x1, x),
			std::fmod(r.y1, x)
		);
	}

	friend RectT<T> operator &(const RectT<T>& a, const RectT<T>& b) { return RectT<T>(std::max(a.x0, b.x0), std::max(a.y0, b.y0), std::min(a.x1, b.x1), std::min(a.y1, b.y1)); }
	friend RectT<T> operator |(const RectT<T>& a, const RectT<T>& b) { return RectT<T>(std::min(a.x0, b.x0), std::min(a.y0, b.y0), std::max(a.x1, b.x1), std::max(a.y1, b.y1)); }

	RectT<T> operator -() const { return RectT<T>(-a, -b); }

	RectT<T>& operator +=(const TVector2<T>& v)
	{
		if (&v == &a) return (*this) += TVector2<T>(v);
		a += v;
		b += v;
		return *this;
	}
	RectT<T>& operator -=(const TVector2<T>& v)
	{
		if (&v == &a) return (*this) -= TVector2<T>(v);
		a -= v;
		b -= v;
		return *this;
	}
	RectT<T>& operator *=(const TVector2<T>& v)
	{
		if (&v == &a) return (*this) *= TVector2<T>(v);
		a *= v;
		b *= v;
		return *this;
	}
	RectT<T>& operator /=(const TVector2<T>& v)
	{
		if (&v == &a) return (*this) /= TVector2<T>(v);
		a /= v;
		b /= v;
		return *this;
	}
	RectT<T>& operator &=(const TVector2<T>& v)
	{
		if (&v == &a) return (*this) &= TVector2<T>(v);
		a += v;
		b -= v;
		return *this;
	}
	RectT<T>& operator |=(const TVector2<T>& v)
	{
		if (&v == &a) return (*this) |= TVector2<T>(v);
		a -= v;
		b += v;
		return *this;
	}
	RectT<T>& operator +=(const RectT<T>& g)
	{
		a += g.a;
		b += g.b;
		return *this;
	}
	RectT<T>& operator -=(const RectT<T>& g)
	{
		a -= g.a;
		b -= g.b;
		return *this;
	}
	RectT<T>& operator +=(T x)
	{
		x0 += x;
		y0 += x;
		x1 += x;
		y1 += x;
		return *this;
	}
	RectT<T>& operator -=(T x)
	{
		x0 -= x;
		y0 -= x;
		x1 -= x;
		y1 -= x;
		return *this;
	}
	RectT<T>& operator *=(T x)
	{
		x0 *= x;
		y0 *= x;
		x1 *= x;
		y1 *= x;
		return *this;
	}
	RectT<T>& operator /=(T x)
	{
		x0 /= x;
		y0 /= x;
		x1 /= x;
		y1 /= x;
		return *this;
	}
	RectT<T>& operator &=(T x)
	{
		x0 += x;
		y0 += x;
		x1 -= x;
		y1 -= x;
		return *this;
	}
	RectT<T>& operator |=(T x)
	{
		x0 -= x;
		y0 -= x;
		x1 += x;
		y1 += x;
		return *this;
	}

	// Операторы %= для целочисленных типов
	template<typename U = T> requires std::integral<U>
	RectT<T>& operator %=(const TVector2<T>& v)
	{
		if (&v == &a) return (*this) %= TVector2<T>(v);
		a %= v;
		b %= v;
		return *this;
	}

	template<typename U = T> requires std::integral<U>
	RectT<T>& operator %=(T x)
	{
		x0 %= x;
		y0 %= x;
		x1 %= x;
		y1 %= x;
		return *this;
	}

	// Операторы %= для типов с плавающей точкой
	template<typename U = T> requires std::floating_point<U>
	RectT<T>& operator %=(const TVector2<T>& v)
	{
		a.x = std::fmod(a.x, v.x);
		a.y = std::fmod(a.y, v.y);
		b.x = std::fmod(b.x, v.x);
		b.y = std::fmod(b.y, v.y);
		return *this;
	}

	template<typename U = T> requires std::floating_point<U>
	RectT<T>& operator %=(T x)
	{
		x0 = std::fmod(x0, x);
		y0 = std::fmod(y0, x);
		x1 = std::fmod(x1, x);
		y1 = std::fmod(y1, x);
		return *this;
	}

	explicit operator bool() const { return !!(*this); }
};

typedef RectT<float> RectF;
typedef RectT<int> RectI;

RectF ERectF = RectF(0, 0, -1, -1);

static const Vector2F M_1_V2F(-1.0f, -1.0f);
static const Vector2F Z_V2F;
static const Vector2I Z_V2I;
static const RectF E_RF(0.0f, 0.0f, -1.0f, -1.0f);
static const Vector2F V_DFS(1.0F, 5.0f);

int classCount = 0;
int classNumber() { return classCount++; }

class Linked;
class ustring;
class LSArray;
class LS2Array;
class JSONData;
struct JSONValue;
struct JSONResult;

class Linked
{
public:
	Int64 _links = 0;
	bool _global = false;
public:
	Linked(bool global = false) { _global = global; }
	virtual ~Linked() {}
	void free() { if (!_global && --_links <= 0) delete this; }
	void addLink() { _links++; }
	void addLink(int dl)
	{
		_links += dl;
		if (!_global && _links <= 0) delete this;
	}
	void dirAddLink(int dl) { _links += dl; }
	void dirZeroLink() { _links = 0; }
	Int64 links() const { return _links; }
	virtual void global(bool global) { _global = global; }
	virtual bool global() { return _global; }
	virtual void changed() {}
	virtual void* createInstance() const { return new Linked; }
	virtual void copyFields(const void* a) {}
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const {}
	virtual bool loadFields(JSONData* data, LS2Array* classes) { return false; }
	virtual int classId() { return -1; }\
};

class string8 : public Linked, public std::string
{
public:
	string8() : std::string() {}
	string8(const char* s) : std::string(s) {}
	string8(const string8& s) : std::string(s) {}
	string8(const string& s) : std::string(s) {}
	virtual ~string8() {}
};

void saveBool(ustring& buffer, int tab, const char* name, bool value);
void saveInt(ustring& buffer, int tab, const char* name, int value);
void saveUInt(ustring& buffer, int tab, const char* name, Uint32 value);
void saveUCharArray(ustring& buffer, int tab, unsigned char* array, int count, const char* name);
void saveUIntArray(ustring& buffer, int tab, Uint32* array, int count, const char* name);
void saveDouble(ustring& buffer, int tab, const char* name, double value);
void saveFloat(ustring& buffer, int tab, const char* name, float value);
void saveString(ustring& buffer, int tab, const char* name, const ustring& value);
void saveSB(ustring& buffer, int tab);
void saveSE(ustring& buffer, int tab);
void saveAB(ustring& buffer, int tab);
void saveAE(ustring& buffer, int tab);
void saveRGB(ustring& buffer, int tab, const char* name, const RGBAColor& value);
void saveVector2F(ustring& buffer, int tab, const char* name, const Vector2F& value);
void saveVector2I(ustring& buffer, int tab, const char* name, const Vector2I& value);
void saveRectF(ustring& buffer, int tab, const char* name, const RectF& value);
void savePointer(ustring& buffer, int tab, const char* name, void* value);
template<class T> void saveClass(ustring& buffer, int tab, const char* name, const T& value, LSArray* classes);
template<class T> void savePtr(ustring& buffer, int tab, void* ptr, int count, LSArray* classes, ustring name = "data");
template<class T> void saveClassToFile(const ustring& path, const T& value);

void* getPointer(const ustring* s);

bool loadBool(bool& obj, JSONData* data, const char* name);
bool loadInt(int& obj, JSONData* data, const char* name);
bool loadUInt(Uint32& obj, JSONData* data, const char* name);
bool loadUCharArray(unsigned char* array, JSONData* data, int count, const char* name);
bool loadUIntArray(Uint32* array, JSONData* data, int count, const char* name);
bool loadDouble(double& obj, JSONData* data, const char* name);
bool loadFloat(float& obj, JSONData* data, const char* name);
bool loadRGB(RGBAColor& obj, JSONData* data, const char* name);
bool loadRectF(RectF& obj, JSONData* data, const char* name);
bool loadVector2F(Vector2F& obj, JSONData* data, const char* name);
bool loadVector2I(Vector2I& obj, JSONData* data, const char* name);
bool loadString(ustring*& obj, JSONData* data, const char* name, LS2Array* classes, bool mayBeNull, bool link);
bool loadStringIn(ustring* obj, JSONData* data, const char* name, LS2Array* classes);
bool loadPointer(void*& obj, JSONData* data, const char* name);
bool loadString(ustring& obj, JSONData* data, const char* name);
template<class T> bool loadClass(T& value, JSONValue* fObj, LS2Array* classes);
template<class T> bool loadClass(T& value, JSONData* data, const char* name, LS2Array* classes);
template<class T> bool loadClass(T& obj, ustring* buffer);
template<class T> bool loadPtr(void* ptr, int count, JSONData* data, const char* name, LS2Array* classes);
template<class T> bool loadClassFromFile(T& res, const ustring& path);
ustring* getStrByName(JSONData* data, const char* name);

#include "Dim.hpp"
#include "ImageData.hpp"
#define pustring ustring*

constexpr int BitArrayCount = 16;

class BitArray : public Linked
{
protected:
	Uint32 _data[BitArrayCount] = {};
public:
	BitArray() {}
	BitArray(const BitArray& x) { if (this != &x) memcpy(_data, x._data, sizeof(_data)); }
	inline void set(int index, bool value)
	{
		Uint32 el = (Uint32)index >> (Uint32)5;
		Uint32 bit = (Uint32)index & (Uint32)31;
		if (value) _data[el] |= ((Uint32)1 << bit);
		else _data[el] &= ~((Uint32)1 << bit);
	}
	inline bool get(int index) const
	{
		Uint32 el = (Uint32)index >> (Uint32)5;
		Uint32 bit = (Uint32)index & (Uint32)31;
		return (_data[el] & ((Uint32)1 << bit)) ? true : false;
	}
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override { saveUIntArray(buffer, tab, (Uint32*)_data, BitArrayCount, "data"); }
	virtual bool loadFields(JSONData* data, LS2Array* classes) override { return loadUIntArray((Uint32*)_data, data, BitArrayCount, "data"); }

	BitArray& operator = (const BitArray& x) { if (this != &x) memcpy(_data, x._data, sizeof(Uint32) * BitArrayCount); return *this; }
};

#define VPROP(type, name)\
protected:\
	type _##name;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { _##name = param; }\

#define VPROPD(type, name, value)\
protected:\
	type _##name = value;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { _##name = param; }\

#define VPROPC(type, name)\
protected:\
	type _##name;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { if (_##name != param) { _##name = param; changed(); } }\

#define VPROPCD(type, name, value)\
protected:\
	type _##name = value;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { if (_##name != param) { _##name = param; changed(); } }\

#define VPROPL(type, name)\
protected:\
	type _##name;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { tagSet(&_##name, param); }\

#define VPROPLD(type, name, value)\
protected:\
	type _##name = value;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { tagSet(&_##name, param); }\

#define VPROPLC(type, name)\
protected:\
	type _##name;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { if (_##name != param) { tagSet(&_##name, param); changed(); } }\

#define VPROPLCD(type, name, value)\
protected:\
	type _##name = value;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { if (_##name != param) { tagSet(&_##name, param); changed(); } }\

//------------------------------------------------------------------

#define PROP(type, name)\
protected:\
	type _##name;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { _##name = param; }\

#define PROPD(type, name, value)\
protected:\
	type _##name = value;\
public:\
	virtual type name() const { return _##name; }\
	virtual void name(type param) { _##name = param; }\

#define PROPC(type, name)\
protected:\
	type _##name;\
public:\
	 type name() const { return _##name; }\
	 void name(type param) { if (_##name != param) { _##name = param; changed(); } }\

#define PROPCD(type, name, value)\
protected:\
	type _##name = value;\
public:\
	 type name() const { return _##name; }\
	 void name(type param) { if (_##name != param) { _##name = param; changed(); } }\

#define PROPL(type, name)\
protected:\
	type _##name;\
public:\
	 type name() const { return _##name; }\
	 void name(type param) { tagSet(&_##name, param); }\

#define PROPLD(type, name, value)\
protected:\
	type _##name = value;\
public:\
	 type name() const { return _##name; }\
	 void name(type param) { tagSet(&_##name, param); }\

#define PROPLC(type, name)\
protected:\
	type _##name;\
public:\
	 type name() const { return _##name; }\
	 void name(type param) { if (_##name != param) { tagSet(&_##name, param); changed(); } }\

#define PROPLCD(type, name, value)\
protected:\
	type _##name = value;\
public:\
	 type name() const { return _##name; }\
	 void name(type param) { if (_##name != param) { tagSet(&_##name, param); changed(); } }\

//------------------------------------------------------------------

#define FPROP(name, index)\
public:\
	virtual bool name() const { return _flags.get(index); }\
	virtual void name(bool param) { _flags.set(index, param); }\

#define FPROPC(name, index)\
public:\
	virtual bool name() const { return _flags.get(index); }\
	virtual void name(bool param) { if (_flags.get(index) != param) { _flags.set(index, param); changed(); } }\

#define LINKP(link, type, name, obj)\
public:\
	virtual type name() { return obj::name(); }\
	virtual void name(type name) { link->name(name); obj::name(name); }\

#define CLINKP(link, type, name, obj)\
public:\
	virtual type name() const { return obj::name(); }\
	virtual void name(type name) { link->name(name); obj::name(name); }\

Uint32 chSpace = 32;

//ustring sEOLn("\r\n", true);
//ustring sTab("    ", true);
ustring sSpace(" ", true);
ustring sEmpty("", true);
ustring sTrue("true", true);
ustring sTrueRus("истина", true);
ustring sFalse("false", true);
ustring sFalseRus("ложь", true);
ustring sColumnSpace(", ", true);
ustring sDigits16("0123456789abcdefABCDEF", true);
ustring sDigits8("01234567", true);
ustring sDigits10("0123456789", true);
ustring sDigits2("01", true);
ustring sPlusMinus("+-", true);
ustring sMantissa16("xX", true);
ustring sMantissa10("eEtT", true);
ustring sMantissa8("oO", true);
ustring sMantissa2("bB", true);
ustring sMantissa(sMantissa2 + sMantissa8 + sMantissa10 + sMantissa16, 0, true);
ustring sIdentAEn("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ", true);
ustring sIdentARu("абвгдеёжзийклмнопрстуфхцчшщъыьэюяАБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ_", true);
ustring sIdentA(sIdentAEn + sIdentARu, 0, true);
ustring sIdent(sIdentA + sDigits10, 0, true);
ustring sZero("0", true);
ustring sLowRu("абвгдеёжзийклмнопрстуфхцчшщъыьэюя", true);
ustring sHighRu("АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ", true);

Uint32 chBackslash = '\\';
Uint32 chPlus = '+';
Uint32 chMinus = '-';
Uint32 chPoint = '.';
Uint32 chZero = '0';
Uint32 chTab = '\t';

enum HOType { hoNone, hoSet, hoIns, hoDel };

BEGIN(HistoryOper, public Linked)
protected:
	VPROPD(HOType, type, hoNone);
	VPROPD(int, pos, -1);
	VPROPLD(ustring*, before, nullptr);
	VPROPLD(ustring*, after, nullptr);
public:
	virtual ~HistoryOper()
	{
		tagFree(_before);
		tagFree(_after);
	}
public:
	HistoryOper* clone() const;
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const;
	virtual bool loadFields(JSONData* data, LS2Array* classes);
END(HistoryOper)

#define HISTORYOPERS Array<HistoryOper*, false, false, true, true, false, false>
CLASSDEF(HistoryEventArray, HISTORYOPERS)

BEGIN(HistoryEvent, public HistoryEventArray)
protected:
	VPROP(Vector2I, ssStart);
	VPROP(Vector2I, seStart);
	VPROPD(bool, sqStart, false);
	VPROPD(bool, insStart, true);
	VPROP(Vector2I, ssEnd);
	VPROP(Vector2I, seEnd);
	VPROPD(bool, sqEnd, false);
	VPROPD(bool, insEnd, true);
	VPROPD(int, operNumber, 0);
public:
	CONSTR(HistoryEvent, HistoryEventArray)
public:
	HistoryEvent* clone() const { return (HistoryEvent*)HistoryEventArray::clone(); }
	virtual void copyFields(const void* x) override;
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const;
	virtual bool loadFields(JSONData* data, LS2Array* classes);
END(HistoryEvent)

#define HISTORYEVENTS Array<HistoryEvent*, false, false, true, true, false, false>
CLASSDEF(HistoryArray, HISTORYEVENTS)

int MAX_HISTORY_COUNT = 1000;

BEGIN(History, public HistoryArray)
protected:
	VPROPD(int, operNumber, 0);
public:
	CONSTR(History, HistoryArray)
public:
	History* clone() const { return (History*)HistoryArray::clone(); }
	virtual void copyFields(const void* x) override;
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const;
	virtual bool loadFields(JSONData* data, LS2Array* classes);
END(History)

BEGIN(Lines, public TextLines)
public:
	CONSTR(Lines, TextLines)
	Lines(const Lines* l);
public:
	VPROPLD(History*, history, nullptr)
public:
	Lines(const char* s) { split(s, sEOLn); }
	Lines(const ustring* s) { split(s, sEOLn); }
	Lines(const ustring& s) { split(&s, sEOLn); }
	Lines(std::initializer_list<const char*> init)
	{
		constructor();
		for (const char* str : init) add(new ustring(str));
	}
	Lines(std::initializer_list<ustring> init)
	{
		constructor();
		for (ustring str : init) add(new ustring(str));
	}
	Lines(std::initializer_list<ustring*> init)
	{
		constructor();
		for (ustring* str : init) add(str);
	}
	~Lines() { tagFree(_history); }

	virtual void fillPtr(ustring** ptr, int count) noexcept override;
	ustring toString() { return join(sEOLn); }
	ustring* ntoString() { return njoin(sEOLn); }
	void fromString(const ustring& s) { clear(); split((ustring*)&s, sEOLn); }
	void fromString(ustring* s) { clear(); split(s, sEOLn); }
	void addString(const ustring& s) { split((ustring*)&s, sEOLn); }
	void addString(ustring* s) { split(s, sEOLn); }
	void insertCopy(int pos, const ustring* const* ptr, int count) { for (int i = 0; i < count; i++) insert(pos + i, new ustring(*ptr[i])); }
	void addCopy(ustring* s) { add(new ustring(*s)); }
	void addCopy(const ustring& s) { add(new ustring(s)); }

	virtual void split(const ustring* s, const ustring& d);
	virtual void split(const char* s, const ustring& d)
	{
		ustring a(s);
		split(&a, sEOLn);
	}
	virtual ustring join(const ustring& d);
	virtual ustring* njoin(const ustring& d);
	virtual bool contains(const ustring& s);

	virtual Vector2I blockRemove(Vector2I from, Vector2I to, bool square, bool newStr);
	virtual ustring blockGet(Vector2I from, Vector2I to, bool square);
	virtual Vector2I blockSet(ustring text, Vector2I from, bool square, bool newStr);
	virtual void strJoin(Vector2I from, bool newStr);
	virtual Vector2I strSplit(Vector2I from);
	virtual void strChar(Vector2I from, const ustring& str, bool insertMode, bool newStr);

	virtual History* histStart();
	virtual bool histRestore(Vector2I& ss, Vector2I& se, bool& square, bool& insertMode, int dir);
	virtual void histClear();
	virtual void operBefore(ustring* str, int pos = -1);
	virtual void operAfter(ustring* str, int pos = -1);
	virtual void operBeforeAfter(ustring* stra, ustring* strb, int pos = -1);
	virtual HistoryEvent* eventRestore(int dir);
	virtual HistoryEvent* eventStart(Vector2I ss, Vector2I se, bool square, bool insertMode);
	virtual HistoryEvent* eventCancel();
	virtual HistoryEvent* eventCurr();
	virtual HistoryEvent* eventEnd(Vector2I ss, Vector2I se, bool square, bool insertMode);
	virtual HistoryOper* operNew(HOType type, int pos = -1, ustring* stra = nullptr, ustring* strb = nullptr);
	virtual HistoryOper* operCurr();
	virtual bool operDelete();

	Lines* clone() const { return (Lines*)TextLines::clone(); }
	virtual void copyFields(const void* x) override;
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const;
	virtual bool loadFields(JSONData* data, LS2Array* classes);

	virtual bool loadFromFile(const ustring& path, bool clear = true, bool repltab = true);
	virtual bool saveToFile(const ustring& path, bool windowsNewLine = true, bool useBOM = false, bool repltab = true) const;
END(Lines)

#include "Scaner.hpp"
#include "JSON.cpp"
#include "Tools.cpp"
