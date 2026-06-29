#pragma once

//Мои контейнеры

#include <concepts>
#include <string.h>
#include <type_traits>

class ustring;
class Data;
class Linked;

template<typename T> concept IsLinked =
std::is_pointer_v<T> &&
std::is_base_of_v<Linked, std::remove_pointer_t<T>>&&
std::is_convertible_v<T, Linked*>;	

template<typename T> concept IsUString = std::same_as<ustring, std::remove_pointer_t<T>>;
template<typename T> concept IsData = std::same_as<Data, std::remove_pointer_t<T>>;

template<typename T> concept IsComparable = requires(T a, T b)
{
	{ a > b } -> std::convertible_to<bool>;
	{ a == b } -> std::convertible_to<bool>;
};

template<typename T> concept IsExistsCompare =
requires(T a, T b) {  { a->compare(b) } -> std::same_as<int>; } || 
requires(T a, T b) { { a.compare(b) } -> std::same_as<int>; };

template<typename T> concept IsSetable = requires(T a, T b)
{
	a = b;
};

template<typename T> concept IsNamed = requires(T obj, ustring* n)
{
	{ obj.name() } -> std::same_as<ustring*>;
	{ obj.name(n) } -> std::same_as<void>;
};

template<typename T> concept IsRootable = requires(T obj)
{
	obj->root();
	obj->root(obj);
};

template<typename T> concept IsClonable = requires(T obj)
{
	obj->clone();
};

template<typename T> concept HasLoadSaveFieldsPtr = requires(T obj)
{
	obj->saveFields;
	obj->loadFields;
};

template<typename T> concept HasLoadSaveFields = requires(T obj)
{
	obj.loadFields;
	obj.saveFields;
};

template<typename T> concept IsSimple =
std::is_scalar_v<T> ||
std::is_reference_v<T> ||
std::is_function_v<T> ||
std::is_enum_v<T> ||
std::is_arithmetic_v<T> ||
std::is_fundamental_v<T> ||
std::is_pointer_v<T>;

#define ARRAY_TEMPLATE template<class T, bool nameableClass, bool rootableClass, bool linkedClass, bool linkedArray, bool rootableArray, bool sortedArray>
#define ARRAY_TYPE Array<T, nameableClass, rootableClass, linkedClass, linkedArray, rootableArray, sortedArray>

Uint64 space64 = 32;

class BaseArray {};
ARRAY_TEMPLATE class Array : public std::conditional_t<linkedClass, Linked, BaseArray>
{
	public:
		typedef int Compare(const T&, const T&);
		static int stdCompare(const T& a, const T& b);
		inline static T defaultValue = T{};
		inline static T defaultFill = T{};
	protected:
		T* _data = nullptr;
		[[no_unique_address]] std::conditional_t<rootableClass, T, std::monostate> _root;
		[[no_unique_address]] std::conditional_t<nameableClass, ustring*, std::monostate> _name;
		[[no_unique_address]] std::conditional_t<sortedArray, Compare*, std::monostate> _compare;
		[[no_unique_address]] std::conditional_t<sortedArray, bool, std::monostate> _isSorting;
		[[no_unique_address]] std::conditional_t<sortedArray, bool, std::monostate> _isAscending;
		T _fill = T{};
		bool _isOnlyUnique = false;
		bool _isFilling = true;
		int _count = 0;
		int _size = 0;
		bool _readOnly = false;
	public:
		virtual void insertInternal(int pos, T* ptr, int count = 1, bool noRootLink = false) noexcept;
		virtual void clearDataInternal(T* ptr, int count) noexcept;
		virtual int findInternal(const T& a, int from, int to, int dir) const noexcept;
		virtual int findInternal(const T* ptr, int count, int from, int to, int n, int dir) const noexcept;
		virtual int compareObj(const T& a, const T& b) const { if constexpr (sortedArray) return _compare ? _compare(a, b) : stdCompare(a, b); else return stdCompare(a, b); }
		int indexSortInternal(const T& value, int from, int to, int dir, Compare* cmpFirst = nullptr) const noexcept requires(sortedArray);
		virtual T onGetData(T obj) const { return obj; }
		virtual bool onSetData(int idx, T obj) { return false; }
	public:
		void sysCount(int count) { _count = count; }
		void sysResize();
		void constructor()
		{
			if constexpr (std::is_same_v<T, Uint32>) _fill = 32UL;
			if constexpr (rootableClass) _root = nullptr;
			if constexpr (nameableClass) _name = nullptr;
			if constexpr (sortedArray)
			{
				_compare = nullptr;
				_isSorting = false;
				_isAscending = true;
			}
		}
		void setFields(const ARRAY_TYPE& a)
		{
			if constexpr (rootableClass) _root = a._root;
			if constexpr (nameableClass) _name = nullptr;
			if constexpr (sortedArray)
			{
				_compare = a._compare;
				_isSorting = a._isSorting;
				_isAscending = a._isAscending;
			}
			if constexpr (linkedArray && IsLinked<T>) tagSet(&_fill, a._fill);
			else copyPtr(_fill, a._fill);
			_isFilling = a._isFilling;
			_isOnlyUnique = a._isOnlyUnique;
		}
		void setDataNullPtr()
		{
			_data = nullptr;
			_size = 0;
			_count = 0;
		}
		void setFillNullPtr()
		{
			if constexpr (linkedArray && IsLinked<T>) tagSet(&_fill, T{});
			else copyPtr(_fill, T{});
		}
		void constructor(const ARRAY_TYPE& a)
		{
			_data = a._data;
			_size = a._size;
			_count = a._count;
			setFields(a);
		}
		void move(ARRAY_TYPE& x)
		{
			if (this != &x && !readOnly())
			{
				if constexpr (linkedArray && IsLinked<T>) clearPtr(_data, _count);
				delete[] _data;
				if constexpr (nameableClass) tagSet(&_name, nullptr);
				constructor(x);
				x.setDataNullPtr();
			}
		}
	public:
		T root() const noexcept requires (rootableClass && std::is_pointer_v<T>&& std::is_class_v<std::remove_pointer_t<T>>) { return _root; }
		ustring* name() const noexcept requires(nameableClass) { return _name; }
		Compare* cmpFunc() const noexcept requires(sortedArray) { return _compare; }
		T fill() const noexcept { return _fill; }
		bool isFilling() const noexcept { return _isFilling; }
		bool isAscending() const noexcept requires(sortedArray) { return _isAscending; }
		bool isSorting() const noexcept requires(sortedArray) { return _isSorting; }
		bool isOnlyUnique() const noexcept requires(sortedArray) { return _isOnlyUnique; }
		void root(T root) noexcept requires (rootableClass && std::is_pointer_v<T>&& std::is_class_v<std::remove_pointer_t<T>>) { _root = root; }
		void name(ustring* name) noexcept requires(nameableClass) { tagSet(&_name, name); }
		void name(const char* name) noexcept requires(nameableClass);
		void name(const ustring& name) noexcept requires(nameableClass);
		void cmpFunc(Compare* compare) noexcept requires(sortedArray) { _compare = compare; }
		void isFilling(bool isFilling) noexcept { _isFilling = isFilling; }
		void fill(const T& fill) noexcept 
		{ 
			if constexpr (linkedArray && IsLinked<T>) tagSet(&_fill, fill);
			else copyPtr(_fill, fill);
		}
		void isSorting(bool isSorting, int dir = 0) noexcept requires(sortedArray)
		{ 
			if (readOnly()) return;
			_isSorting = isSorting;
			if (_isSorting) init(_data, _count, dir);
		}
		void isAscending(bool isAscending) noexcept requires(sortedArray) { _isAscending = isAscending; }
		void isOnlyUnique(bool isOnlyUnique, int dir = 0) noexcept requires(sortedArray)
		{ 
			if (readOnly()) return;
			_isOnlyUnique = isOnlyUnique;
			if (_isOnlyUnique) init(_data, _count, dir);
		}
		void readOnly(bool readOnly) noexcept { _readOnly = readOnly; }
		bool readOnly() const noexcept { return _readOnly; }

		virtual void clearPtr(T& ptr) noexcept;
		virtual void clearPtr(T* ptr, int count) noexcept;
		virtual void initPtr(const T& ptr) noexcept;
		virtual void initPtr(T* ptr, int count) noexcept;
		virtual void fillPtr(T* ptr, int count) noexcept;
		virtual void copyPtr(T& dest, const T& src) noexcept;
		virtual void copyPtr(T* dest, const T* src, int count) noexcept;
		virtual void xchgPtr(T& dest, T& src) noexcept;
		virtual void xchgPtr(int i, int j) noexcept;

		Array(std::initializer_list<T> init, bool global = false) requires(linkedClass)
		{
			Linked::_global = global;
			constructor();
			this->init((T*)init.begin(), (int)init.size());
		}
		Array(std::initializer_list<T> init) requires(!linkedClass)
		{
			constructor();
			this->init((T*)init.begin(), init.size());
		}
		Array(ARRAY_TYPE&& m) noexcept
		{
			constructor(m);
			m.setDataNullPtr();
			m.setFillNullPtr();
		}
		Array() noexcept { constructor(); }
		Array(T* ptr, int count = 1) noexcept
		{ 
			constructor();
			init(ptr, count); 
		}
		Array(const ARRAY_TYPE& a, int pos = 0, int count = -1) noexcept
		{
			constructor();
			init(a, pos, count);
		}
		Array(const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept
		{
			constructor();
			init(a, b);
		}
		virtual ~Array() noexcept
		{ 
			clear();
			if constexpr (nameableClass) tagFree(_name);
			if constexpr (linkedArray && IsLinked<T>) clearPtr(_fill);
			if constexpr (linkedArray && IsLinked<T>) tagFree(&_fill);
		}

		void clearData(T* ptr = nullptr) noexcept;
		virtual void clear();
		T* data() const noexcept { return _data; }
		int count() const noexcept { return _count; }
		bool count(int count) noexcept;
		bool length(int count) noexcept;
		int newSize(int count) noexcept;
		ARRAY_TYPE& init(T* ptr, int count = 1, int dir = 0) noexcept;
		ARRAY_TYPE& init(const ARRAY_TYPE& a, int pos = 0, int count = -1, int dir = 0) noexcept;
		ARRAY_TYPE& init(const ARRAY_TYPE& a, const ARRAY_TYPE& b, int dir = 0) noexcept;
		int getdata(int pos, void* ptr, int count = 1) noexcept;
		bool insert(int pos, T* ptr, int count = 1, int dir = 0) noexcept;
		bool insert(int pos, const T& a, int dir = 0) noexcept { return insert(pos, (T*)&a, 1, dir); }
		bool insert(int pos, const ARRAY_TYPE& a, int dir = 0) noexcept { return insert(pos, a._data, a._count, dir); }
		bool add(const T& a, int dir = 0) noexcept { return insert(_count, (T*)&a, 1, dir); }
		int remove(int pos, int count = 1) noexcept;
		int find(const T& a, int from = 0, int to = -1, int dir = 0) const noexcept;
		int find(const T* ptr, int count, int from = 0, int to = -1, int n = 1, int dir = 1) const noexcept;
		int find(const ARRAY_TYPE& a, int pos = 0, int count = -1, int from = 0, int to = -1, int n = 1, int dir = 1) const noexcept;
		int remove(const T& a, int dir = 1) noexcept;
		int indexSort(const T& value, int from = 0, int to = -1, int dir = 0, Compare* cmpFirst = nullptr) noexcept requires(sortedArray);
		ARRAY_TYPE range(int pos = 0, int count = -1) const noexcept { return ARRAY_TYPE(*this, pos, count); }
		ARRAY_TYPE* nrange(int pos = 0, int count = -1) const noexcept { return new ARRAY_TYPE(*this, pos, count); }
		ARRAY_TYPE substr(int pos, int count) const noexcept { return ARRAY_TYPE(*this, pos, count); }
		ARRAY_TYPE* nsubstr(int pos, int count) const noexcept { return new ARRAY_TYPE(*this, pos, count); }
		ARRAY_TYPE erange(int pos = 0, int count = -1) const noexcept;
		ARRAY_TYPE* nerange(int pos = 0, int count = -1) const noexcept;
		int compare(const ARRAY_TYPE& x) const noexcept;
		bool equalAt(const ARRAY_TYPE& x, int pos) const noexcept;
		ARRAY_TYPE& reverse(int pos = 0, int c = -1) noexcept;
		ARRAY_TYPE& mul(int c) noexcept;

		T at(int pos) const 
		{ 
			if (pos < 0 || pos >= _count) return defaultValue; 
			return onGetData(_data[pos]);
		}
		void at(int pos, const T& value)
		{ 
			if (readOnly()) return;
			if (pos < 0) pos += _count;
			if (pos < 0) return;
			if (pos >= _count) count(pos + 1); 
			if (onSetData(pos, value)) return;
			if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>))
			{
				if constexpr (linkedArray && IsLinked<T>)
				{
					initPtr(value);
					clearPtr(_data[pos]);
				}
				copyPtr(_data[pos], value);
			}
			else copyPtr(_data[pos], value);
		}
		T& operator [] (int pos) 
		{ 
			if (pos < 0) pos += _count; 
			if (pos < 0) return defaultValue; 
			if (pos >= _count) count(pos + 1); 
			return _data[pos]; 
		}

		explicit operator bool() const noexcept { return _count != 0; }
		bool operator ! () noexcept { return !(bool)(*this); }
		ARRAY_TYPE operator + () const noexcept { return ARRAY_TYPE(*this); }
		ARRAY_TYPE operator - () const noexcept
		{ 
			ARRAY_TYPE x(*this); 
			x.reverse(); 
			return x; 
		}
		ARRAY_TYPE& operator = (const char* s) noexcept requires(std::is_same_v<T, Uint32>) { return init(s); }
		ARRAY_TYPE& operator = (const ARRAY_TYPE& x) noexcept { return init(x); }
		ARRAY_TYPE& operator = (ARRAY_TYPE&& x) noexcept 
		{ 
			if (readOnly()) return;
			move(x);
			return *this;
		}
		friend ARRAY_TYPE operator + (const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept { return ARRAY_TYPE(a, b); }
		friend ARRAY_TYPE operator + (const ARRAY_TYPE& a, const T& b) noexcept
		{ 
			ARRAY_TYPE x(a); 
			x.add(b);
			return *this;
		}
		friend ARRAY_TYPE operator - (const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept
		{ 
			ARRAY_TYPE x(b);
			x.reverse();
			return ARRAY_TYPE(a, x);
		}
		friend ARRAY_TYPE operator * (const ARRAY_TYPE& a, int c) noexcept
		{ 
			ARRAY_TYPE x(a); 
			x.mul(c);
			return x;
		}
		ARRAY_TYPE& operator -= (const ARRAY_TYPE& b) noexcept
		{ 
			if (readOnly()) return;
			ARRAY_TYPE x(b);
			x.reverse();
			return init(*this, x);
		}
		ARRAY_TYPE& operator += (const ARRAY_TYPE& b) noexcept
		{ 
			if (readOnly()) return;
			insert(_count, b._data, b._count);
			return *this; 
		}
		ARRAY_TYPE& operator += (const T& a) noexcept
		{
			if (readOnly()) return;
			add(a);
			return *this;
		}
		ARRAY_TYPE& operator *= (int c) noexcept { return mul(c); }
		friend bool operator == (const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept { return a.compare(b) == 0; }
		friend bool operator != (const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept { return a.compare(b) != 0; }
		friend bool operator > (const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept { return a.compare(b) > 0; }
		friend bool operator < (const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept { return a.compare(b) < 0; }
		friend bool operator >= (const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept { return a.compare(b) >= 0; }
		friend bool operator <= (const ARRAY_TYPE& a, const ARRAY_TYPE& b) noexcept { return a.compare(b) <= 0; }

		struct iterator
		{
			protected:
				T* m_ptr;
				ARRAY_TYPE* m_root;
			public:
				T* ptr() { return m_ptr; }
				ARRAY_TYPE* root() { return m_root; }
				iterator(const iterator& i) : m_ptr(i.m_ptr), m_root(i.m_root) {}
				iterator(ARRAY_TYPE* r, T* ptr = nullptr) : m_ptr(ptr ? ptr : r->data()), m_root(r) {}
				iterator(ARRAY_TYPE& r, T* ptr = nullptr) : m_ptr(ptr ? ptr : r.data()), m_root(&r) {}

				int index() { return m_root ? m_ptr - m_root->_data : -1; }
				T* index(int i) { if (m_root) return m_ptr = m_root->_data + i; return nullptr; }

				T& operator*() const { return *m_ptr; }
				T* operator->() { return m_ptr; }

				iterator& operator++() { m_ptr++; return *this; }
				iterator operator++(int) { iterator tmp = *this; ++(*this); return tmp; }

				iterator& operator--() { m_ptr--; return *this; }
				iterator operator--(int) { iterator tmp = *this; --(*this); return tmp; }

				iterator& operator+=(int i) { m_ptr += i; return *this; }
				iterator& operator-=(int i) { m_ptr -= i; return *this; }
				iterator operator+(int i) { return iterator(m_root, m_ptr + i); }
				iterator operator-(int i) { return iterator(m_root, m_ptr - i); }

				friend bool operator==(const iterator& a, const iterator& b) { return a.m_ptr == b.m_ptr; };
				friend bool operator!=(const iterator& a, const iterator& b) { return a.m_ptr != b.m_ptr; };
				friend bool operator>(const iterator& a, const iterator& b) { return a.m_ptr > b.m_ptr; };
				friend bool operator<(const iterator& a, const iterator& b) { return a.m_ptr < b.m_ptr; };
				friend bool operator>=(const iterator& a, const iterator& b) { return a.m_ptr >= b.m_ptr; };
				friend bool operator<=(const iterator& a, const iterator& b) { return a.m_ptr <= b.m_ptr; };
		};

		struct reverse_iterator
		{
			protected:
				T* m_ptr;
				ARRAY_TYPE* m_root;
			public:
				T* ptr() { return m_ptr; }
				ARRAY_TYPE* root() { return m_root; }
				reverse_iterator(const reverse_iterator& i) : m_ptr(i.m_ptr), m_root(i.m_root) {}
				reverse_iterator(ARRAY_TYPE* r, T* ptr = nullptr) : m_ptr(ptr ? ptr : r->data() + r->count() - 1), m_root(r) {}
				reverse_iterator(ARRAY_TYPE& r, T* ptr = nullptr) : m_ptr(ptr ? ptr : r.data() + r.count() - 1), m_root(&r) {}

				int index() { return m_root ? m_ptr - (m_root->_data + m_root->_count - 1) : -1; }
				T* index(int i) { if (m_root) return m_ptr = m_root->_data + m_root->_count - 1 - i; return nullptr; }

				T& operator*() const { return *m_ptr; }
				T* operator->() { return m_ptr; }

				reverse_iterator& operator++() { m_ptr--; return *this; }
				reverse_iterator operator++(int) { reverse_iterator tmp = *this; ++(*this); return tmp; }

				reverse_iterator& operator--() { m_ptr++; return *this; }
				reverse_iterator operator--(int) { reverse_iterator tmp = *this; --(*this); return tmp; }

				reverse_iterator& operator+=(int i) { m_ptr -= i; return *this; }
				reverse_iterator& operator-=(int i) { m_ptr += i; return *this; }
				reverse_iterator operator+(int i) { return reverse_iterator(m_root, m_ptr - i); }
				reverse_iterator operator-(int i) { return reverse_iterator(m_root, m_ptr + i); }

				friend bool operator==(const reverse_iterator& a, const reverse_iterator& b) { return a.m_ptr == b.m_ptr; }
				friend bool operator!=(const reverse_iterator& a, const reverse_iterator& b) { return a.m_ptr != b.m_ptr; }
				friend bool operator>(const reverse_iterator& a, const reverse_iterator& b) { return a.m_ptr < b.m_ptr; }
				friend bool operator<(const reverse_iterator& a, const reverse_iterator& b) { return a.m_ptr > b.m_ptr; }
				friend bool operator>=(const reverse_iterator& a, const reverse_iterator& b) { return a.m_ptr <= b.m_ptr; }
				friend bool operator<=(const reverse_iterator& a, const reverse_iterator& b) { return a.m_ptr >= b.m_ptr; }
		};

		struct const_iterator
		{
			protected:
				const T* m_ptr;
				const ARRAY_TYPE* m_root;
			public:
				const T* ptr() const { return m_ptr; }
				const ARRAY_TYPE* root() const { return m_root; }

				const_iterator(const const_iterator& i) : m_ptr(i.m_ptr), m_root(i.m_root) {}
				const_iterator(const ARRAY_TYPE* r, const T* ptr = nullptr) : m_ptr(ptr ? ptr : r->data()), m_root(r) {}
				const_iterator(const ARRAY_TYPE& r, const T* ptr = nullptr) : m_ptr(ptr ? ptr : r.data()), m_root(&r) {}
				const_iterator(const iterator& i) { m_ptr = ((iterator &)i).ptr(); m_root = ((iterator&)i).root(); }

				int index() const { return m_root ? m_ptr - m_root->_data : -1; }
				const T* index(int i)
				{	
					if (m_root) return m_ptr = m_root->_data + i;
					return nullptr;
				}

				const T& operator*() const { return *m_ptr; }
				const T* operator->() const { return m_ptr; }

				const_iterator& operator++() { m_ptr++; return *this; }
				const_iterator operator++(int) 
				{
					const_iterator tmp = *this;
					++(*this);
					return tmp;
				}

				const_iterator& operator--() { m_ptr--; return *this; }
				const_iterator operator--(int) 
				{
					const_iterator tmp = *this;
					--(*this);
					return tmp;
				}

				const_iterator& operator+=(int i) { m_ptr += i; return *this; }
				const_iterator& operator-=(int i) { m_ptr -= i; return *this; }
				const_iterator operator+(int i) const {	return const_iterator(m_root, m_ptr + i); }
				const_iterator operator-(int i) const { return const_iterator(m_root, m_ptr - i); }

				friend bool operator==(const const_iterator& a, const const_iterator& b) { return a.m_ptr == b.m_ptr; }
				friend bool operator!=(const const_iterator& a, const const_iterator& b) { return a.m_ptr != b.m_ptr; }
				friend bool operator>(const const_iterator& a, const const_iterator& b) { return a.m_ptr > b.m_ptr; }
				friend bool operator<(const const_iterator& a, const const_iterator& b) { return a.m_ptr < b.m_ptr; }
				friend bool operator>=(const const_iterator& a, const const_iterator& b) { return a.m_ptr >= b.m_ptr; }
				friend bool operator<=(const const_iterator& a, const const_iterator& b) { return a.m_ptr <= b.m_ptr; }

				friend bool operator==(const const_iterator& a, const iterator& b) { return a.m_ptr == b.ptr(); }
				friend bool operator!=(const const_iterator& a, const iterator& b) { return a.m_ptr != b.ptr(); }
				friend bool operator==(const iterator& a, const const_iterator& b) { return a.ptr() == b.m_ptr; }
				friend bool operator!=(const iterator& a, const const_iterator& b) { return a.ptr() != b.m_ptr; }
		};

		struct const_reverse_iterator
		{
		protected:
			const T* m_ptr;
			const ARRAY_TYPE* m_root;
		public:
			const T* ptr() const { return m_ptr; }
			const ARRAY_TYPE* root() const { return m_root; }

			const_reverse_iterator(const const_reverse_iterator& i) : m_ptr(i.m_ptr), m_root(i.m_root) {}
			const_reverse_iterator(const ARRAY_TYPE* r, const T* ptr = nullptr) : m_ptr(ptr ? ptr : r->data() + r->count() - 1), m_root(r) {}
			const_reverse_iterator(const ARRAY_TYPE& r, const T* ptr = nullptr) : m_ptr(ptr ? ptr : r.data() + r.count() - 1), m_root(&r) {}
			const_reverse_iterator(const reverse_iterator& i) { m_ptr = ((reverse_iterator&)i).ptr(); m_root = ((reverse_iterator&)i).root(); }

			int index() const {	return m_root ? m_ptr - (m_root->_data + m_root->_count - 1) : -1; }
			const T* index(int i)
			{
				if (m_root) return m_ptr = m_root->_data + m_root->_count - 1 - i;
				return nullptr;
			}

			const T& operator*() const { return *m_ptr; }
			const T* operator->() const { return m_ptr; }

			const_reverse_iterator& operator++() { m_ptr--; return *this; }
			const_reverse_iterator operator++(int) 
			{
				const_reverse_iterator tmp = *this;
				++(*this);
				return tmp;
			}

			const_reverse_iterator& operator--() { m_ptr++; return *this; }
			const_reverse_iterator operator--(int) 
			{
				const_reverse_iterator tmp = *this;
				--(*this);
				return tmp;
			}

			const_reverse_iterator& operator+=(int i) { m_ptr -= i; return *this; }
			const_reverse_iterator& operator-=(int i) { m_ptr += i; return *this; }
			const_reverse_iterator operator+(int i) const { return const_reverse_iterator(m_root, m_ptr - i); }
			const_reverse_iterator operator-(int i) const { return const_reverse_iterator(m_root, m_ptr + i); }

			friend bool operator==(const const_reverse_iterator& a, const const_reverse_iterator& b) { return a.m_ptr == b.m_ptr; }
			friend bool operator!=(const const_reverse_iterator& a, const const_reverse_iterator& b) { return a.m_ptr != b.m_ptr; }
			friend bool operator>(const const_reverse_iterator& a, const const_reverse_iterator& b) { return a.m_ptr < b.m_ptr; }
			friend bool operator<(const const_reverse_iterator& a, const const_reverse_iterator& b) { return a.m_ptr > b.m_ptr; }
			friend bool operator>=(const const_reverse_iterator& a, const const_reverse_iterator& b) { return a.m_ptr <= b.m_ptr; }
			friend bool operator<=(const const_reverse_iterator& a, const const_reverse_iterator& b) { return a.m_ptr >= b.m_ptr; }

			friend bool operator==(const const_reverse_iterator& a, const reverse_iterator& b) { return a.m_ptr == b.ptr(); }
			friend bool operator!=(const const_reverse_iterator& a, const reverse_iterator& b) { return a.m_ptr != b.ptr();	}
			friend bool operator==(const reverse_iterator& a, const const_reverse_iterator& b) { return a.ptr() == b.m_ptr; }
			friend bool operator!=(const reverse_iterator& a, const const_reverse_iterator& b) { return a.ptr() != b.m_ptr; }
		};

		iterator begin() noexcept { return iterator(this, _data); }
		iterator begin(int i) noexcept { return iterator(this, _data + i); }
		iterator end() noexcept { return iterator(this, _data + _count); }
		iterator end(int i) noexcept { return iterator(this, _data + _count - i); }

		const_iterator cbegin() const noexcept { return const_iterator(this, _data); }
		const_iterator cbegin(int i) const noexcept { return const_iterator(this, _data + i); }
		const_iterator cend() const noexcept { return const_iterator(this, _data + _count); }
		const_iterator cend(int i) const noexcept { return const_iterator(this, _data + _count - i); }

		reverse_iterator rbegin() noexcept { return reverse_iterator(this, _data + _count - 1); }
		reverse_iterator rbegin(int i) noexcept { return reverse_iterator(this, _data + _count - 1 - i); }
		reverse_iterator rend() noexcept { return reverse_iterator(this, _data - 1); }
		reverse_iterator rend(int i) noexcept { return reverse_iterator(this, _data - 1 + i); }

		const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(this, _data + _count - 1); }
		const_reverse_iterator crbegin(int i) const noexcept { return const_reverse_iterator(this, _data + _count - 1 - i); }
		const_reverse_iterator crend() const noexcept { return const_reverse_iterator(this, _data - 1); }
		const_reverse_iterator crend(int i) const noexcept { return const_reverse_iterator(this, _data - 1 + i); }

		ARRAY_TYPE* clone() const
		{
			ARRAY_TYPE* res = (ARRAY_TYPE*)createInstance();
			res->copyFields((void*)this);
			return res;
		}
		virtual void* createInstance() const { return new ARRAY_TYPE; }
		virtual void copyFields(const void* a);
		virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const;
		virtual bool loadFields(JSONData* data, LS2Array* classes);

		template<typename Func> requires std::invocable<Func, T&> void forEach(Func&& func) 
		{
			for (int i = 0; i < _count; ++i)
				func(_data[i]);   // T& - ссылка на элемент (для указателей это ссылка на указатель)
		}

		// Рекурсивный forEach: сначала рекурсивно обрабатывает детей (если у элемента есть forEachR),
		// затем применяет func к текущему элементу, и в конце – к самому контейнеру,
		// если T – указатель и this можно привести к T.
		template<typename Func> requires std::invocable<Func, T&> void forEachR(Func&& func) 
		{
			// 1. Обработка детей (элементов)
			for (int i = 0; i < _count; ++i) 
			{
				// Проверяем, есть ли у элемента метод forEachR, который можно вызвать с func
				if constexpr (requires { _data[i].forEachR(std::forward<Func>(func)); })
					// Если элемент – тип, имеющий forEachR, вызываем его рекурсивно
					_data[i].forEachR(std::forward<Func>(func));
				else if constexpr (requires { _data[i]->forEachR(std::forward<Func>(func)); })
					// Если элемент – указатель на тип, имеющий forEachR, вызываем его рекурсивно
					_data[i]->forEachR(std::forward<Func>(func));
				// Иначе просто применяем func к элементу
				else func(_data[i]);
			}

			// 2. Применение func к самому контейнеру (если возможно)
			if constexpr (std::is_pointer_v<T>) 
				// T – указатель (например, View*). Пытаемся привести this к типу T
				if (auto* self = dynamic_cast<T>(this))
					// self имеет тип T (например, View*). Передаём его в func как lvalue,
					// чтобы func получил T& (ссылку на указатель)
					func(self);
			// Если T не указатель, то контейнер не может быть приведён к T&, поэтому ничего не делаем.
		}
};

typedef void* ClassCreate();
typedef int ClassCompare(Linked* const&, Linked* const&);
class ClassInfo
{
protected:
	union
	{
		void* _classCreate;
		void* _classCompare;
		Uint64 _ptrInt;
	};
	char* _name;
public:
	ClassInfo(void* classCreate = nullptr, const char* name = "")
	{ 
		_classCreate = classCreate;
		size_t l = strlen(name);
		_name = new char[l + 1];
		memcpy(_name, name, l + 1); 
	}
	ClassInfo(const ClassInfo& x)
	{
		_classCreate = x._classCreate;
		size_t l = strlen(x._name);
		_name = new char[l + 1];
		memcpy(_name, x._name, l + 1);
	}
	ClassInfo& operator = (const ClassInfo& x)
	{
		_classCreate = x._classCreate;
		delete[] _name;
		size_t l = strlen(x._name);
		_name = new char[l + 1];
		memcpy(_name, x._name, l + 1);
		return *this;
	}
	ClassCreate* classCreate() const { return (ClassCreate*)_classCreate; }
	void classCreate(void* classCreate) { _classCreate = classCreate; }
	ClassCompare* classCompare() const { return (ClassCompare*)_classCompare; }
	void classCompare(void* сlassCompare) { _classCompare = сlassCompare; }
	Uint64 ptrInt() const { return _ptrInt; }
	const char* name() const { return _name; }
	void name(const char* name)
	{
		delete[] _name;
		size_t l = strlen(name);
		_name = new char[l + 1];
		memcpy(_name, name, l + 1);
	}
	virtual ~ClassInfo() { delete[] _name; }
};
class ClassArray : protected Array<ClassInfo, false, false, false, false, false, false>
{
public:
	ClassArray() {}
	int addc(const ClassInfo& x) { add(x); return _count; }
	ClassInfo& at(int i) { return _data[i]; }
	int count() const { return _count; }
};
ClassArray classArray;
class CompareArray : protected Array<ClassInfo, false, false, false, false, false, false>
{
public:
	CompareArray() {}
	int addc(const ClassInfo& x) { add(x); return _count; }
	ClassInfo& at(int i) { return _data[i]; }
	int count() const { return _count; }
	int find(void* compare);
};
CompareArray compareArray;
int CompareArray::find(void* compare)
{
	for (int i = 0; i < _count; i++) if (_data[i].classCompare() == compare) return i;
	return -1;
}

#define USTRING Array<Uint32, false, false, true, false, false, true>

#define BEGIN(name, parent)\
int name##Id = classArray.count();\
class name: parent\
{\
public:\
	static int classIdDef() { return name##Id; }\
	virtual int classId() { return name##Id; }\
	virtual void* createInstance() const { return new name(); }\
	static name* classCreate() { return new name(); }\
private:\

#define BEGIN2(name, parent1, parent2)\
int name##Id = classArray.count();\
class name: parent1, parent2\
{\
public:\
	static int classIdDef() { return name##Id; }\
	virtual int classId() { return name##Id; }\
	virtual void* createInstance() const { return new name(); }\
	static name* classCreate() { return new name(); }\
private:\

#define END(name)\
};\
int name##NextId = classArray.addc(ClassInfo(&name::classCreate, #name));\

#define CFE(name)\
}\
int name##Id = compareArray.addc(ClassInfo(&name, #name)) - 1;\

static int CompareByPtr(void*& a, void*& b)
{
	return a == b ? 0 : a > b ? 1 : -1;
CFE(CompareByPtr)

#define CONSTR(Dim, Array)\
public:\
	using Array::Array;\
	Dim(const Dim& a, int pos = 0, int count = -1) : Array(a, pos, count) {}\
	Dim(const Dim& a, const Dim& b) : Array(a, b) {}\

BEGIN(ustring, public USTRING)
public:
	CONSTR(ustring, Array)
	string8 utf8() const noexcept;
	string8* nutf8() const noexcept;
	ustring toJSON() const noexcept;
	ustring(const char* s, bool global = false) noexcept
	{
		Linked::_global = global;
		constructor();
		init(s);
	}
	ustring(const std::string& s, bool global = false) noexcept
	{
		Linked::_global = global;
		constructor();
		init(s);
	}
	void move(ustring& x) noexcept
	{
		if (readOnly()) return;
		USTRING::move(x);
	}
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
	virtual bool loadFields(JSONData* data, LS2Array* classes) override;
	ustring& init(const char* s, int count = -1) noexcept;
	ustring& init(const string& s) noexcept { return init(&s ? s.c_str() : ""); }
	ustring& init(Uint32* ptr, int count = 1, int dir = 0) noexcept 
	{ 
		if (readOnly()) return *this;
		return (ustring&)USTRING::init(ptr, count, dir);
	}
	ustring& init(const ustring& a, int pos = 0, int count = -1, int dir = 0) noexcept 
	{ 
		if (readOnly()) return *this;
		return (ustring&)USTRING::init(a, pos, count, dir);
	}
	ustring& init(const ustring& a, const ustring& b, int dir = 0) noexcept 
	{ 
		if (readOnly()) return *this;
		return (ustring&)USTRING::init(a, b, dir); 
	}
	ustring range(int pos = 0, int count = -1) const noexcept { return substr(pos, count); }
	ustring* nrange(int pos = 0, int count = -1) const noexcept { return nsubstr(pos, count); }
	ustring substr(int pos, int count) const noexcept { return ustring(*this, pos, count); }
	ustring* nsubstr(int pos, int count) const noexcept { return new ustring(*this, pos, count); }
	ustring upperTo() const noexcept;
	ustring lowerTo() const noexcept;
	ustring* nupperTo() const noexcept;
	ustring* nlowerTo() const noexcept;
	ustring& upper() noexcept;
	ustring& lower() noexcept;
	ustring erange(int pos = 0, int count = -1, int dir = 0) const noexcept;
	ustring* nerange(int pos = 0, int count = -1, int dir = 0) const noexcept;
	ustring esubstr(int pos, int count) const noexcept { return erange(pos, count); }
	ustring* nesubstr(int pos, int count) const noexcept { return nerange(pos, count); }
	ustring& reverse(int pos = 0, int c = -1) noexcept { USTRING::reverse(pos, c); return *this; }
	ustring& mul(int c) noexcept 
	{ 
		USTRING::mul(c); 
		return *this;
	}
	ustring* clone() { return (ustring*)USTRING::clone(); }
	ustring operator + () const noexcept { return ustring(*this); }
	ustring operator - () const noexcept
	{
		ustring x(*this);
		x.reverse();
		return x;
	}
	ustring& operator = (const char* s) noexcept { return (ustring&)init(s); }
	ustring& operator = (const ustring& x) noexcept { return (ustring&)init(x); }
	ustring& operator = (ustring&& x) noexcept
	{
		move(x);
		return *this;
	}
	friend ustring operator + (const ustring& a, const ustring& b) noexcept { return ustring(a, b); }
	friend ustring operator + (const ustring& a, const Uint32& b) noexcept
	{
		ustring x(a);
		x.add(b);
		return x;
	}
	friend ustring operator - (const ustring& a, const ustring& b) noexcept
	{
		ustring x(b);
		x.reverse();
		return ustring(a, x);
	}
	friend ustring operator * (const ustring& a, int c) noexcept
	{
		ustring x(a);
		x.mul(c);
		return x;
	}
	ustring& operator -= (const ustring& b) noexcept
	{
		if (readOnly()) return *this;
		ustring x(b);
		x.reverse();
		return init(*this, x);
	}
	ustring& operator += (const ustring& b) noexcept
	{
		if (readOnly()) return *this;
		insert(_count, b._data, b._count);
		return *this;
	}
	ustring& operator += (const Uint32& a) noexcept
	{
		if (readOnly()) return *this;
		add(a);
		return *this;
	}
	ustring& operator *= (int c) noexcept { return mul(c); }
	friend bool operator == (const ustring& a, const ustring& b) noexcept { return a.compare(b) == 0; }
	friend bool operator != (const ustring& a, const ustring& b) noexcept { return a.compare(b) != 0; }
	friend bool operator > (const ustring& a, const ustring& b) noexcept { return a.compare(b) > 0; }
	friend bool operator < (const ustring& a, const ustring& b) noexcept { return a.compare(b) < 0; }
	friend bool operator >= (const ustring& a, const ustring& b) noexcept { return a.compare(b) >= 0; }
	friend bool operator <= (const ustring& a, const ustring& b) noexcept { return a.compare(b) <= 0; }
END(ustring)
ustring sEOLn("\r\n", true);
ustring sTab("    ", true);

void ustring::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	saveBool(buffer, tab, "isSorting", _isSorting);
	saveBool(buffer, tab, "isAscending", _isAscending);
	saveBool(buffer, tab, "isFilling", _isFilling);
	saveBool(buffer, tab, "readOnly", _readOnly);
	saveUInt(buffer, tab, "fill", _fill);
	int idx = compareArray.find(_compare);
	saveInt(buffer, tab, "compare", idx);
	buffer += sEOLn + sTab * tab + "\"data\": " + toJSON() + ",";
}

bool ustring::loadFields(JSONData* data, LS2Array* classes)
{
	if (!loadBool(_isSorting, data, "isSorting")) return false;
	if (!loadBool(_isAscending, data, "isAscending")) return false;
	if (!loadBool(_isFilling, data, "isFilling")) return false;
	if (!loadBool(_readOnly, data, "readOnly")) return false;
	if (!loadUInt(_fill, data, "fill")) return false;
	int idx;
	if (!loadInt(idx, data, "compare")) return false;
	if (idx < 0 || idx >= compareArray.count()) _compare = nullptr; else _compare = (Compare*)(compareArray.at(idx).classCompare());
	if (!loadStringIn(this, data, "data", classes)) return false;
	return true;
}

#define CLASSDEF(name, type)\
BEGIN(name, public type)\
CONSTR(name, Array)\
END(name)\

#define TEXT_LINES Array<ustring*, false, false, true, true, false, true>
CLASSDEF(TextLines, TEXT_LINES)

#define COLLECTION Array<Linked*, true, true, true, true, true, true>
CLASSDEF(Collection, COLLECTION)

#define DATA_CLASS Array<char, false, false, true, false, false, true>
BEGIN(Data, public DATA_CLASS)
CONSTR(Data, Array)
	virtual void saveFields(ustring& buffer, int tab, LSArray* classes) const override;
	virtual bool loadFields(JSONData* data, LS2Array* classes) override;
END(Data)

#define LINKED_ARRAY Array<Linked*, false, false, false, false, false, false>
CLASSDEF(LinkedArray, LINKED_ARRAY)

void Data::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	saveBool(buffer, tab, "isSorting", _isSorting);
	saveBool(buffer, tab, "isAscending", _isAscending);
	saveBool(buffer, tab, "isFilling", _isFilling);
	saveBool(buffer, tab, "readOnly", _readOnly);
	saveUInt(buffer, tab, "fill", _fill);
	int idx = compareArray.find(_compare);
	saveInt(buffer, tab, "compare", idx);
	buffer += sEOLn + sTab * tab;

	ustring str;
	str.length(_count * 6);
	int j = 0;
	Uint32* d = str.data();
	for (int i = 0; i < _count; i++)
	{
		Uint32 x = (Uint32)(unsigned char)_data[i];
		if (x < 0x20 || x >= 0x7F || x == '\\' || x == '"')
		{
			static const char hex_chars[] = "0123456789ABCDEF";
			d[j++] = '\\';
			d[j++] = 'u';
			d[j++] = '0';
			d[j++] = '0';
			d[j++] = hex_chars[(x >> 4) & 0x0F];
			d[j++] = hex_chars[x & 0x0F];
		}
		else d[j++] = x;
	}
	str.sysCount(j);
	buffer += "\"data\": \"" + str + "\",";
}

bool Data::loadFields(JSONData* data, LS2Array* classes)
{
	clear();

	if (!loadBool(_isSorting, data, "isSorting")) return false;
	if (!loadBool(_isAscending, data, "isAscending")) return false;
	if (!loadBool(_isFilling, data, "isFilling")) return false;
	if (!loadBool(_readOnly, data, "readOnly")) return false;
	Uint32 x;
	if (!loadUInt(x, data, "fill")) return false;
	*(unsigned char*)&_fill = (unsigned char)x;
	int idx;
	if (!loadInt(idx, data, "compare")) return false;
	if (idx < 0 || idx >= compareArray.count()) _compare = nullptr; else _compare = (Compare*)(compareArray.at(idx).classCompare());

	ustring* str = getStrByName(data, "data");
	if (!str) return false;

	Uint32* d = str->data();
	int c = str->count();
	length(c);
	for (int i = 0; i < c; i++)	_data[i] = (char)d[i];
	return true;
}

#define LINKED_ARRAY_SORTED Array<void*, false, false, true, false, false, true>
class LSArray : public LINKED_ARRAY_SORTED
{
public:
	LSArray() { _isSorting = true; }
	LSArray(const LSArray& a, int pos = 0, int count = -1) : LINKED_ARRAY_SORTED(a, pos, count) { _isSorting = true; }
	LSArray(const LSArray& a, const LSArray& b) : LINKED_ARRAY_SORTED(a, b) { _isSorting = true; }
};

class Key2L : public BaseArray
{
protected:
	void* _savePtr;
	void* _memPtr;
public:
	void* sp() { return _savePtr; }
	void* mp() { return _memPtr; }
public:
	void sp(void* sp) { _savePtr = sp; }
	void mp(void* mp) { _memPtr = mp; }
public:
	Key2L() { _savePtr = nullptr; _memPtr = nullptr; }
	Key2L(void* sp, void* mp) { _savePtr = sp; _memPtr = mp; }
	Key2L(const Key2L& key) { _savePtr = key._savePtr; _memPtr = key._memPtr; }
public:
	int compare(const Key2L& a) const { return PCMP8(_savePtr, a._savePtr); }
	int compare(Key2L* a) const { return PCMP8(_savePtr, a->_savePtr); }
	friend bool operator == (const Key2L& a, const Key2L& b) { return a.compare(b) == 0; }
	friend bool operator != (const Key2L& a, const Key2L& b) { return a.compare(b) != 0; }
	friend bool operator > (const Key2L& a, const Key2L& b) { return a.compare(b) > 0; }
	friend bool operator >= (const Key2L& a, const Key2L& b) { return a.compare(b) >= 0; }
	friend bool operator < (const Key2L& a, const Key2L& b) { return a.compare(b) < 0; }
	friend bool operator <= (const Key2L& a, const Key2L& b) { return a.compare(b) <= 0; }
	Key2L& operator = (const Key2L& x)
	{
		_savePtr = x._savePtr;
		_memPtr = x._memPtr;
		return *this;
	}
	Key2L* clone() const { return new Key2L(*this); }
	virtual ~Key2L() {}
};

#define LINKED2_ARRAY Array<Key2L, false, false, true, false, false, true>
class LS2Array : public LINKED2_ARRAY
{
public:
	LS2Array() { _isSorting = true; }
	LS2Array(const LS2Array& a, int pos = 0, int count = -1) : LINKED2_ARRAY(a, pos, count) { _isSorting = true; }
	LS2Array(const LS2Array& a, const LS2Array& b) : LINKED2_ARRAY(a, b) { _isSorting = true; }
};

template <class Key, class Value>
class KeyValue : public Linked
{
protected:
	Key _key;
	Value* _value;
public:
	KeyValue() { _value = nullptr; }
	KeyValue(const Key& key, Value* value)
	{
		if constexpr (IsSetable<Key>) _key = key; else memcpy(&_key, &key, sizeof(Key));
		_value = value;
		if constexpr (IsLinked<Value*>) tagLink(_value);
	}
	virtual ~KeyValue() { if constexpr (IsLinked<Value*>) tagFree(_value); }
	Key& key() { return _key; }
	void key(const Key& key) { if constexpr (IsSetable<Key>) _key = key; else memcpy(&_key, &key, sizeof(Key)); }
	Value* value() const { return _value; }
	void value(Value* value) { if constexpr (IsLinked<Value*>) tagSet(&_value, value); else _value = value; }
	KeyValue* clone() const
	{
		KeyValue* kv = new KeyValue(_key, _value);
		return kv;
	}
};

#define DICT_CLASS Array<KeyValue<Key, Value>*, false, false, true, false, false, true>
#define DICT_DEF template <class Key, class Value> requires IsExistsCompare<Key> && IsSetable<Key>
#define DICT Dict<Key, Value>
DICT_DEF class Dict : protected DICT_CLASS
{
public:
	Dict() 
	{ 
		DICT_CLASS::_isSorting = true;
		DICT_CLASS::_isOnlyUnique = true;
		DICT_CLASS::_isAscending = true;
	}
	Dict(const Dict& d, int pos = 0, int count = -1) : DICT_CLASS(d, pos, count) {}
	Dict(const Dict& a, const Dict& b) : DICT_CLASS(a, b) {}
	virtual void* createInstance() const { return new Dict(); }
	Dict* clone() { return DICT_CLASS::clone(); }
	int indexSort(const Key& key);
	int count() { return DICT_CLASS::count(); }
	KeyValue<Key, Value>* operator[] (const Key& key)
	{
		int pos = indexSort(key);
		if (pos >= 0) return DICT_CLASS::_data[pos];
		KeyValue<Key, Value>* newPair = new KeyValue<Key, Value>(key, nullptr);
		DICT_CLASS::insertInternal(~pos, &newPair, 1);
		return newPair;
	}
	KeyValue<Key, Value>* at(int idx) { return DICT_CLASS::at(idx); }
	bool remove(KeyValue<Key, Value>* pair)
	{
		int idx = find(pair);
		if (idx >= 0)
		{
			remove(idx);
			return true;
		}
		return false;
	}
	bool remove(const Key& key)
	{
		int idx = indexSort(key);
		if (idx >= 0)
		{
			remove(idx);
			return true;
		}
		return false;
	}
	Value* at(const Key& key)
	{
		int pos = indexSort(key);
		return pos >= 0 ? DICT_CLASS::_data[pos]->value() : nullptr;
	}
	void at(const Key& key, Value* value)
	{
		int pos = indexSort(key);
		if (pos >= 0)
		{
			DICT_CLASS::_data[pos]->value(value);
			return;
		}
		KeyValue<Key, Value>* newPair = new KeyValue<Key, Value>(key, value);
		DICT_CLASS::insertInternal(~pos, &newPair, 1);
	}
};

DICT_DEF int DICT::indexSort(const Key& key)
{
	int left = 0;
	int right = DICT_CLASS::_count - 1;
	while (left <= right)
	{
		int mid = left + ((right - left) >> 1);
		KeyValue<Key, Value>* me = DICT_CLASS::_data[mid];
		int cmp = me->key().compare(key);
		if (!cmp) return mid;
		if (DICT_CLASS::_isAscending ? cmp < 0 : cmp > 0) left = mid + 1; else right = mid - 1;
	}
	return ~left;
}

ARRAY_TEMPLATE void ARRAY_TYPE::copyFields(const void* a)
{
	ARRAY_TYPE* res = (ARRAY_TYPE*)a;
	setFields(*res);
	if constexpr (IsNamed<ARRAY_TYPE>) if (_name) name(new ustring(*res->_name));
	length(res->_count);
	if constexpr (IsClonable<T>)
	{
		for (int i = 0; i < _count; i++)
		{
			T curr = res->_data[i];
			_data[i] = curr ? (T)curr->clone() : nullptr;
		}
		if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>))
		{
			initPtr(_data, _count);
		}
	}
	else
	{
		copyPtr(_data, res->_data, _count);
		if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>))
		{
			initPtr(_data, _count);
		}
	}
	_readOnly = res->_readOnly;
}

ARRAY_TEMPLATE int ARRAY_TYPE::stdCompare(const T& a, const T& b)
{
	if constexpr (std::is_pointer_v<T>)
	{
		if constexpr (IsExistsCompare<std::remove_pointer_t<T>>)
		{
			if (!a && !b) return 0;
			if (!b) return 1;
			if (!a) return -1;
			return a->compare(*b);
		}
		else if constexpr (IsComparable<std::remove_pointer_t<T>>)
		{
			if (!a && !b) return 0;
			if (!b) return 1; 
			if (!a) return -1;
			return *a == *b ? 0 : *a < *b ? -1 : 1;
		}
		else if constexpr (IsNamed<std::remove_pointer_t<T>>)
		{
			bool a_valid = a && a->name();
			bool b_valid = b && b->name();

			if (!a_valid && !b_valid) return 0;
			if (!a_valid) return -1;
			if (!b_valid) return 1;

			return a->name()->compare(*b->name());
		}
		else return PCMP8(a, b);
	}
	else if constexpr (IsExistsCompare<T>) { return a.compare(b); }
	else if constexpr (IsComparable<T>) { return a == b ? 0 : a < b ? -1 : 1; }
	else if constexpr (IsNamed<T>)
	{
		bool a_valid = a.name();
		bool b_valid = b.name();

		if (!a_valid && !b_valid) return 0;
		if (!a_valid) return -1;
		if (!b_valid) return 1;

		return a.name()->compare(*b.name());
	}
	else if constexpr (sizeof(T) == 1) { return CMP1(a, b) }
	else if constexpr (sizeof(T) == 2) { return CMP2(a, b) }
	else if constexpr (sizeof(T) == 4) { return CMP4(a, b) }
	else if constexpr (sizeof(T) == 8) { return CMP8(a, b) }
	else { return memcmp(&a, &b, sizeof(T)); }
}

#pragma warning(push)
#pragma warning(disable: 6385)
ARRAY_TEMPLATE ARRAY_TYPE& ARRAY_TYPE::mul(int c) noexcept
{
	if (readOnly()) return *this;
	if (!_count) return *this;
	if (c == 0)
	{
		clear();
		return *this;
	}
	if (c == 1) return *this;
	if (_isOnlyUnique)
	{
		if constexpr (sortedArray) if (_isSorting) return *this;
		if (c < 0) reverse();
		return *this;
	}
	if constexpr (sortedArray)
	{
		if (!_isSorting)
		{
			if (!c || !_count) return *this;
			if (c < 0)
			{
				reverse();
				c = -c;
			}
			if (c == 1) return *this;
			int oldc = _count;
			length(_count * c);
			T* d = _data + oldc;
			if constexpr (linkedArray && IsLinked<T>)
			{
				for (int i = 0; i < _count; i++)
				{
					T x{};
					copyPtr(x, _data[i]);
					if (x) x->addLink(c - 1);
				}
			}
			for (int i = 1; i < c; i++, d += oldc) copyPtr(d, _data, oldc);
		}
		else
		{
			if (c < 0) c = -c;
			if (c == 1) return *this;
			int len = c * _count;
			int _size = newSize(len);
			T* newData = new T[_size];
			if constexpr (linkedArray && IsLinked<T>)
			{
				for (int i = 0; i < _count; i++)
				{
					T x{};
					copyPtr(x, _data[i]);
					if (x) x->addLink(c - 1);
				}
			}
			for (int i = 0, k = 0; i < _count; i++) for (int j = 0; j < c; j++, k++) copyPtr(newData[k], _data[i]);
			delete[] _data;
			_data = newData;
		}
	}
	else
	{
		if (!c || !_count) return *this;
		if (c < 0)
		{
			reverse();
			c = -c;
		}
		if (c == 1) return *this;
		int oldc = _count;
		length(_count * c);
		T* d = _data + oldc;
		if constexpr (linkedArray && IsLinked<T>)
		{
			for (int i = 0; i < _count; i++)
			{
				T x{};
				copyPtr(x, _data[i]);
				if (x) x->addLink(c - 1);
			}
		}
		for (int i = 1; i < c; i++, d += oldc) copyPtr(d, _data, oldc);
	}
	return *this;
}
#pragma warning(pop)

ARRAY_TEMPLATE void ARRAY_TYPE::name(const char* name) noexcept requires(nameableClass) { tagSet(&_name, new ustring(name)); }
ARRAY_TEMPLATE void ARRAY_TYPE::name(const ustring& name) noexcept requires(nameableClass) { tagSet(&_name, new ustring(name)); }

ARRAY_TEMPLATE int ARRAY_TYPE::getdata(int pos, void* ptr, int count) noexcept
{
	if (pos < 0) pos = count + pos;
	if (count < 0) count += _count + 1;
	if (pos + count > _count) count = _count - pos;
	if (pos < 0 || pos >= _count || count < 0) return 0;
	if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>)) initPtr(_data + pos, count);
	copyPtr((T*)ptr, _data + pos, count);
	return count;
}

ARRAY_TEMPLATE ARRAY_TYPE& ARRAY_TYPE::reverse(int pos, int c) noexcept
{
	if (readOnly()) return *this;
	if constexpr (sortedArray) if (_isSorting) return *this;
	if (!_count) return *this;
	if (pos < 0) pos = _count + pos;
	if (c < 0) c += _count + 1;
	if (pos + c > _count) c = _count - pos;
	if (pos < 0 || pos >= _count || c <= 0) return *this;
	for (T* d0 = _data + pos, *d1 = d0 + c - 1; d0 < d1; d0++, d1--) xchgPtr(*d0, *d1);
	return *this;
}

ARRAY_TEMPLATE bool ARRAY_TYPE::equalAt(const ARRAY_TYPE& x, int pos) const noexcept
{
	if (pos < 0) pos += _count;
	if (pos < 0 || pos + x._count > _count) return false;
	for (int i = pos; i < pos + x._count; i++) if (compareObj(_data[i], x._data[i - pos])) return false;
	return true;
}

ARRAY_TEMPLATE int ARRAY_TYPE::compare(const ARRAY_TYPE& x) const noexcept
{
	for (int i = 0, c = _count > x._count ? x._count : _count; i < c; i++)
	{
		int cmp = compareObj(_data[i], x._data[i]);
		if (cmp) return cmp;
	}
	return _count == x._count ? 0 : _count > x._count ? 1 : -1;
}

ustring ustring::upperTo() const noexcept
{
	ustring res;
	res.length(_count);
	for (int i = 0, c = count(); i < c; i++)
	{
		Uint32 ch = _data[i];
		if (ch >= 'a' && ch <= 'z') ch -= 0x20;
		else if (ch >= 0x0430 && ch <= 0x044F) ch -= 0x20;
		else if (ch == 0x0451) ch = 0x0401;
		res._data[i] = ch;
	}
	return res;
}

ustring ustring::lowerTo() const noexcept
{
	ustring res;
	res.length(_count);
	for (int i = 0, c = count(); i < c; i++)
	{
		Uint32 ch = _data[i];
		if (ch >= 'A' && ch <= 'Z') ch += 0x20;
		else if (ch >= 0x0410 && ch <= 0x042F) ch += 0x20;
		else if (ch == 0x0401) ch = 0x0451;
		res._data[i] = ch;
	}
	return res;
}

ustring* ustring::nupperTo() const noexcept
{
	ustring* res = new ustring;
	res->length(_count);
	for (int i = 0, c = count(); i < c; i++)
	{
		Uint32 ch = _data[i];
		if (ch >= 'a' && ch <= 'z') ch -= 0x20;
		else if (ch >= 0x0430 && ch <= 0x044F) ch -= 0x20;
		else if (ch == 0x0451) ch = 0x0401;
		res->_data[i] = ch;
	}
	return res;
}

ustring* ustring::nlowerTo() const noexcept
{
	ustring* res = new ustring;
	res->length(_count);
	for (int i = 0, c = count(); i < c; i++)
	{
		Uint32 ch = _data[i];
		if (ch >= 'A' && ch <= 'Z') ch += 0x20;
		else if (ch >= 0x0410 && ch <= 0x042F) ch += 0x20;
		else if (ch == 0x0401) ch = 0x0451;
		res->_data[i] = ch;
	}
	return res;
}

ustring& ustring::upper() noexcept
{
	if (readOnly()) return *this;
	for (int i = 0, c = count(); i < c; i++)
	{
		Uint32 ch = _data[i];
		if (ch >= 'a' && ch <= 'z') ch -= 0x20;
		else if (ch >= 0x0430 && ch <= 0x044F) ch -= 0x20;
		else if (ch == 0x0451) ch = 0x0401;
		_data[i] = ch;
	}
	return *this;
}

ustring& ustring::lower() noexcept
{
	if (readOnly()) return *this;
	for (int i = 0, c = count(); i < c; i++)
	{
		Uint32 ch = _data[i];
		if (ch >= 'A' && ch <= 'Z') ch += 0x20;
		else if (ch >= 0x0410 && ch <= 0x042F) ch += 0x20;
		else if (ch == 0x0401) ch = 0x0451;
		_data[i] = ch;
	}
	return *this;
}

ARRAY_TEMPLATE ARRAY_TYPE ARRAY_TYPE::erange(int pos, int count) const noexcept
{
	if (count < 0) count += _count + 1;
	if (pos < 0) pos += _count;
	if (pos < 0) pos = 0;
	ARRAY_TYPE x;
	x.setFields(*this);
	x.length(count);
	int c = pos + count < _count ? count : _count - pos;
	x.copyPtr(x._data, _data + pos, c);
	if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>)) x.initPtr(x._data, c);
	if (count > c) x.fillPtr(x._data + c, count - c);
	return x;
}

ARRAY_TEMPLATE ARRAY_TYPE* ARRAY_TYPE::nerange(int pos, int count) const noexcept
{
	if (count < 0) count += _count + 1;
	if (pos < 0) pos += _count;
	if (pos < 0) pos = 0;
	ARRAY_TYPE* x = new ARRAY_TYPE;
	x->setFields(*this);
	x->length(count);
	int c = pos + count < _count ? count : _count - pos;
	x->copyPtr(x->_data, _data + pos, c);
	if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>)) x->initPtr(x->_data, c);
	if (count > c) x->fillPtr(x->_data + c, count - c);
	return x;
}

ustring ustring::erange(int pos, int count, int dir) const noexcept
{
	if (count < 0) count += _count + 1;
	if (pos < 0) pos += _count;
	if (pos < 0) pos = 0;
	ustring x;
	x.setFields(*this);
	x.length(count);
	int c = pos + count < _count ? count : _count - pos;
	x.copyPtr(x._data, _data + pos, c);
	if (count > c) x.fillPtr(x._data + c, count - c);
	return x;
}

ustring* ustring::nerange(int pos, int count, int dir) const noexcept
{
	if (count < 0) count += _count + 1;
	if (pos < 0) pos += _count;
	if (pos < 0) pos = 0;
	ustring* x = new ustring;
	x->setFields(*this);
	x->length(count);
	int c = pos + count < _count ? count : _count - pos;
	x->copyPtr(x->_data, _data + pos, c);
	if (count > c) x->fillPtr(x->_data + c, count - c);
	return x;
}

string8 ustring::utf8() const noexcept
{
	string8 utf8;
	if (!_count) return utf8;
	for (int i = 0; i < _count; i++)
	{
		Uint32 code_point = _data[i];
		// Проверка на валидность кодовой точки
		if (code_point > 0x10FFFF || (code_point >= 0xD800 && code_point <= 0xDFFF))
		{
			// Возвращаем UTF-8 для U+FFFD (�)
			utf8.push_back(static_cast<char>(0xEF));
			utf8.push_back(static_cast<char>(0xBF));
			utf8.push_back(static_cast<char>(0xBD));
			return utf8;
		}

		// Кодируем в UTF-8
		if (code_point <= 0x7F)
		{	// 1 байт
			utf8.push_back(static_cast<char>(code_point));
		}
		else if (code_point <= 0x7FF)
		{	// 2 байта
			utf8.push_back(static_cast<char>(0xC0 | (code_point >> 6)));
			utf8.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
		}
		else if (code_point <= 0xFFFF)
		{	// 3 байта
			utf8.push_back(static_cast<char>(0xE0 | (code_point >> 12)));
			utf8.push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
			utf8.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
		}
		else if (code_point <= 0x10FFFF)
		{	// 4 байта
			utf8.push_back(static_cast<char>(0xF0 | (code_point >> 18)));
			utf8.push_back(static_cast<char>(0x80 | ((code_point >> 12) & 0x3F)));
			utf8.push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
			utf8.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
		}
		else
		{
			// Если кодовая точка вышла за пределы 0x10FFFF, возвращаем �
			utf8.push_back(static_cast<char>(0xEF));
			utf8.push_back(static_cast<char>(0xBF));
			utf8.push_back(static_cast<char>(0xBD));
			return utf8;
		}
	}
	return utf8;
}

string8* ustring::nutf8() const noexcept
{
	string8* utf8 = new string8;
	if (!_count) return utf8;
	for (int i = 0; i < _count; i++)
	{
		Uint32 code_point = _data[i];
		// Проверка на валидность кодовой точки
		if (code_point > 0x10FFFF || (code_point >= 0xD800 && code_point <= 0xDFFF))
		{
			// Возвращаем UTF-8 для U+FFFD (�)
			utf8->push_back(static_cast<char>(0xEF));
			utf8->push_back(static_cast<char>(0xBF));
			utf8->push_back(static_cast<char>(0xBD));
			return utf8;
		}

		// Кодируем в UTF-8
		if (code_point <= 0x7F)
		{	// 1 байт
			utf8->push_back(static_cast<char>(code_point));
		}
		else if (code_point <= 0x7FF)
		{	// 2 байта
			utf8->push_back(static_cast<char>(0xC0 | (code_point >> 6)));
			utf8->push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
		}
		else if (code_point <= 0xFFFF)
		{	// 3 байта
			utf8->push_back(static_cast<char>(0xE0 | (code_point >> 12)));
			utf8->push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
			utf8->push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
		}
		else if (code_point <= 0x10FFFF)
		{	// 4 байта
			utf8->push_back(static_cast<char>(0xF0 | (code_point >> 18)));
			utf8->push_back(static_cast<char>(0x80 | ((code_point >> 12) & 0x3F)));
			utf8->push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
			utf8->push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
		}
		else
		{
			// Если кодовая точка вышла за пределы 0x10FFFF, возвращаем �
			utf8->push_back(static_cast<char>(0xEF));
			utf8->push_back(static_cast<char>(0xBF));
			utf8->push_back(static_cast<char>(0xBD));
			return utf8;
		}
	}
	return utf8;
}

#pragma warning(disable: 6386)
ustring& ustring::init(const char* s, int count) noexcept
{
	if (readOnly()) return *this;
	clearData();
	if (!s)
	{
		_size = 0;
		_count = 0;
		return *this;
	}
	int len = count < 0 ? (int)strlen(s) : count;
	if (!len) 
	{
		_size = 0;
		_count = 0;
		return *this;
	}
	size_t i = 0;
	_size = newSize(len);
	_data = new Uint32[_size];
	_count = 0;
	while (i < len)
	{
		uint32_t code_point = 0;
		uint8_t first_byte = static_cast<uint8_t>(s[i]);
		size_t num_bytes = 0;
		bool error = false;

		// Определение количества байтов
		if ((first_byte & 0x80) == 0x00)
		{   // 1-byte (0xxxxxxx)
			num_bytes = 1;
			code_point = first_byte;
		}
		else if ((first_byte & 0xE0) == 0xC0)
		{   // 2-byte (110xxxxx)
			num_bytes = 2;
			code_point = first_byte & 0x1F;
		}
		else if ((first_byte & 0xF0) == 0xE0)
		{   // 3-byte (1110xxxx)
			num_bytes = 3;
			code_point = first_byte & 0x0F;
		}
		else if ((first_byte & 0xF8) == 0xF0)
		{   // 4-byte (11110xxx)
			num_bytes = 4;
			code_point = first_byte & 0x07;
		}
		else
		{
			// Неверный первый байт
			_data[_count] = static_cast<Uint32>(0xFFFD);
			_count++;
			i++;
			continue;
		}

		// Проверка на достаточное количество байтов
		if (i + num_bytes > len)
		{
			_data[_count] = static_cast<Uint32>(0xFFFD);
			_count++;
			break;
		}

		// Проверка continuation bytes (10xxxxxx)
		for (size_t j = 1; j < num_bytes; ++j)
		{
			uint8_t next_byte = static_cast<uint8_t>(s[i + j]);
			if ((next_byte & 0xC0) != 0x80)
			{
				error = true;
				break;
			}
			code_point = (code_point << 6) | (next_byte & 0x3F);
		}

		// Проверка валидности кодовой точки
		if (error || code_point > 0x10FFFF || (code_point >= 0xD800 && code_point <= 0xDFFF))
		{
			_data[_count++] = static_cast<Uint32>(0xFFFD);
			i += num_bytes;
			continue;
		}

		// Успешное декодирование
		_data[_count++] = static_cast<Uint32>(code_point);
		i += num_bytes;
	}
	return *this;
}

ARRAY_TEMPLATE void ARRAY_TYPE::clearPtr(T* ptr, int count) noexcept
{
	if constexpr (linkedArray && IsLinked<T>) for (int i = 0; i < count; i++) tagFree(ptr[i]);
}

ARRAY_TEMPLATE void ARRAY_TYPE::initPtr(T* ptr, int count) noexcept
{
	if constexpr (linkedArray && IsLinked<T> && rootableArray && IsRootable<T>)
	{
		for (int i = 0; i < count; i++)
		{
			T v = ptr[i];
			if (v)
			{
				v->addLink();
				v->root((T)this);
			}
		}
	}
	else if constexpr (linkedArray && IsLinked<T>) for (int i = 0; i < count; i++) tagLink(ptr[i]);
	else if constexpr (rootableArray && IsRootable<T>)
	{
		for (int i = 0; i < count; i++)
		{
			T v = ptr[i];
			if (v) v->root((T)this);
		}
	}
}

ARRAY_TEMPLATE void ARRAY_TYPE::clearPtr(T& ptr) noexcept
{
	if constexpr (linkedArray && IsLinked<T>) tagFree(ptr);
}

ARRAY_TEMPLATE void ARRAY_TYPE::initPtr(const T& ptr) noexcept
{
	if constexpr (linkedArray && IsLinked<T> && rootableArray && IsRootable<T>)
	{
		if (ptr)
		{
			ptr->addLink();
			ptr->root((T)this);
		}
	}
	else if constexpr (linkedArray && IsLinked<T>) tagLink(ptr);
	else if constexpr (rootableArray && IsRootable<T>) if (ptr) ptr->root((T)this);
}

ARRAY_TEMPLATE void ARRAY_TYPE::copyPtr(T* dest, const T* src, int count) noexcept
{
	if (dest != src)
	{
		if constexpr (std::is_trivially_copyable_v<T> || !IsSetable<T>) memmove(dest, src, sizeof(T) * count);
		else if ((Uint64)dest < (Uint64)src) for (int i = 0; i < count; i++) dest[i] = src[i]; else for (int i = count - 1; i >= 0; i--) dest[i] = src[i];
	}
}

ARRAY_TEMPLATE void ARRAY_TYPE::copyPtr(T& dest, const T& src) noexcept
{
	if (&dest != &src) { if constexpr (IsSetable<T>) dest = src; else memmove(&dest, &src, sizeof(T)); }
}

ARRAY_TEMPLATE void ARRAY_TYPE::xchgPtr(T& dest, T& src) noexcept
{
	if (&dest != &src)
	{
		if constexpr (IsSetable<T>)
		{
			T a = src;
			src = dest;
			dest = a;
		}
		else
		{
			T a{};
			memcpy(&a, &src, sizeof(T));
			memmove(&src, &dest, sizeof(T));
			memcpy(&dest, &a, sizeof(T));
		}
	}
}

ARRAY_TEMPLATE void ARRAY_TYPE::xchgPtr(int i, int j) noexcept
{
	if (i != j)
	{
		if constexpr (IsSetable<T>)
		{
			T a = _data[i];
			_data[i] = _data[j];
			_data[j] = a;
		}
		else
		{
			T a{};
			memcpy(&a, &data[i], sizeof(T));
			memmove(&data[i], &data[j], sizeof(T));
			memcpy(&data[j], &a, sizeof(T));
		}
	}
}

ARRAY_TEMPLATE void ARRAY_TYPE::fillPtr(T* ptr, int count) noexcept
{
	if constexpr (IsSetable<T>) for (int i = 0; i < count; i++)	ptr[i] = _fill;
	else for (int i = 0; i < count; i++) memcpy(ptr + i, &_fill, sizeof(T));
}

ARRAY_TEMPLATE void ARRAY_TYPE::clear()
{
	if (readOnly()) return;
	clearData(nullptr);
	_count = 0;
	_size = 0;
}

ARRAY_TEMPLATE int ARRAY_TYPE::newSize(int count) noexcept
{
	if (count <= 0) return 0;
	if (count >= _count) 
	{
		if (count < _size) return _size;
		int pageSize = count >> 4;
		if (pageSize < minPage) pageSize = minPage;
		return count + pageSize;
	}
	else 
	{
		int pageSize = count >> 4;
		if (pageSize < minPage) pageSize = minPage;
		if (count < _size - (pageSize << 1)) return count + pageSize;
		return _size;
	}
}

ARRAY_TEMPLATE void ARRAY_TYPE::clearDataInternal(T* ptr, int count) noexcept
{
	if (ptr)
	{
		if constexpr (linkedArray && IsLinked<T>) clearPtr(ptr, count);
		delete[] ptr;
	}
}

ARRAY_TEMPLATE void ARRAY_TYPE::clearData(T* ptr) noexcept
{
	clearDataInternal(_data, _count);
	_data = ptr;
}

ARRAY_TEMPLATE bool ARRAY_TYPE::count(int count) noexcept
{
	if (readOnly()) return false;
	if (count < 0) count += _count;
	if (count < 0) count = 0;
	int size = newSize(count);
	if (!size) 
	{ 
		bool res = _count != 0; 
		clear(); 
		return res; 
	}
	bool res = _count != count || size != _size;
	if (size != _size)
	{
		_size = size;
		T* newData = new T[_size];
		copyPtr(newData, _data, count > _count ? _count : count);
		if (count < _count) clearPtr(_data + count, _count - count);
		delete[] _data;
		_data = newData;
	}
	if (count > _count)
	{
		if (_isFilling && !_isOnlyUnique) fillPtr(_data + _count, count - _count);
		else memset(_data + _count, 0, sizeof(T) * (size_t)(count - _count));
	}
	_count = count;
	return res;
}

ARRAY_TEMPLATE bool ARRAY_TYPE::length(int count) noexcept
{
	if (count < 0) count += _count;
	if (count < 0) count = 0;
	int size = newSize(count);
	if (!size) 
	{ 
		bool res = _count != 0; 
		clear(); 
		return res; 
	}
	bool res = _count != count || size != _size;
	if (size != _size)
	{
		_size = size;
		T* newData = new T[_size];
		copyPtr(newData, _data, count > _count ? _count : count);
		if (count < _count) clearPtr(_data + count, _count - count);
		delete[] _data;
		_data = newData;
	}
	_count = count;
	return res;
}

template<class T> inline bool intersect(const T* a0, int ca, const T* b0, int cb) noexcept
{
	if (!a0 || !b0 || !ca || !cb) return false;
	const T *a1 = a0 + ca - 1, *b1 = b0 + cb - 1;
	const T *max = a0 > b0 ? a0 : b0, *min = a1 < b1 ? a1 : b1;
	return max <= min;
}

ARRAY_TEMPLATE ARRAY_TYPE& ARRAY_TYPE::init(T* ptr, int count, int dir) noexcept
{
	if (readOnly()) return *this;
	T* oldData = _data;
	int oldCount = _count;
	_data = nullptr;
	_count = 0;
	_size = 0;
	if (ptr) insert(0, ptr, count, dir);
	clearDataInternal(oldData, oldCount);
	return *this;
}

ARRAY_TEMPLATE ARRAY_TYPE& ARRAY_TYPE::init(const ARRAY_TYPE& a, int pos, int count, int dir) noexcept
{
	if (readOnly()) return *this;
	clear();
	if (pos < 0) pos += a._count;
	if (pos < 0 || pos > a._count) return *this; 
	if (count < 0) count = a._count - pos + count + 1; 
	if (count > a._count - pos) count = a._count - pos;
	if (count <= 0) return *this;
	init(a._data + pos, count, dir);
	readOnly(a.readOnly());
	return *this;
}

ARRAY_TEMPLATE ARRAY_TYPE& ARRAY_TYPE::init(const ARRAY_TYPE& a, const ARRAY_TYPE& b, int dir) noexcept
{
	if (readOnly()) return *this;
	T* oldData = _data;
	int oldCount = _count;
	_data = nullptr;
	_count = 0;
	_size = 0;
	int pos = 0;
	insert(0, a._data, pos = a._count, dir);
	insert(pos, b._data, b._count, dir);
	readOnly(a.readOnly() && b.readOnly());
	clearDataInternal(oldData, oldCount);
	return *this;
}

ARRAY_TEMPLATE void ARRAY_TYPE::insertInternal(int pos, T* ptr, int count, bool noRootLink) noexcept
{
	if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>)) if (!noRootLink) initPtr(ptr, count);
	int c = pos >= _count ? pos + count : count + _count;
	int size = newSize(c);
	if (_size != size || intersect<T>(ptr, count, _data, _size))
	{
		_size = size;
		T* newData = new T[_size];
		copyPtr(newData, _data, pos < _count ? pos : _count);
		if (pos < _count) copyPtr(newData + pos + count, _data + pos, _count - pos);
		copyPtr(newData + pos, ptr, count);
		delete[] _data;
		_data = newData;
	}
	else
	{
		if (pos < _count) copyPtr(_data + pos + count, _data + pos, _count - pos);
		copyPtr(_data + pos, ptr, count);
	}
	if (pos > _count) fillPtr(_data + _count, pos - _count);
	_count = c;
}

ARRAY_TEMPLATE bool ARRAY_TYPE::insert(int pos, T* ptr, int count, int dir) noexcept
{
	if (readOnly()) return false;
	if (!ptr) return false;
	if (pos < 0) pos += _count + 1;
	if (pos < 0) return false;
	if (!_isFilling && pos > _count) return false;
	if (count < 0) count += _count + 1;
	if (count <= 0) return false;

	if constexpr (sortedArray)
	{
		if (_isSorting)
		{
			if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>)) initPtr(ptr, count);
			void* oldData = nullptr;
			if (intersect<T>(_data, _size, ptr, count))
			{
				T* newData = new T[_size];
				copyPtr(newData, _data, _count);
				delete[] _data;
				_data = newData;
			}
			if (_isOnlyUnique)
			{
				for (int i = 0; i < count; i++)
				{
					pos = indexSortInternal(ptr[i], 0, _count - 1, dir);
					if (pos < 0) insertInternal(~pos, ptr + i, 1, true);
					else
					{
						if constexpr (linkedArray && IsLinked<T>) clearPtr(_data[pos]);
						copyPtr(_data[pos], (T&)ptr[i]);
					}
				}
			}
			else
			{
				for (int i = 0; i < count; i++)
				{
					pos = indexSortInternal(ptr[i], 0, _count - 1, dir);
					if (pos < 0) pos = ~pos;
					insertInternal(pos, ptr + i, 1, true);
				}
			}
			if (oldData) delete[] oldData;
			return true;
		}
		if (_isOnlyUnique)
		{
			if constexpr ((linkedArray || rootableArray) && (IsLinked<T> || IsRootable<T>)) initPtr(ptr, count);
			void* oldData = nullptr;
			if (intersect<T>(_data, _size, ptr, count))
			{
				T* newData = new T[_size];
				copyPtr(newData, _data, _count);
				oldData = _data;
				_data = newData;
			}
			for (int i = 0; i < count; i++)
			{
				int idx = findInternal(ptr[i], 0, _count - 1, dir);
				if (idx < 0) insertInternal(pos++, ptr + i, 1, true);
				else
				{
					if constexpr (linkedArray && IsLinked<T>) clearPtr(_data[idx]);
					copyPtr(_data[idx], (T&)ptr[i]);
				}
			}
			if (oldData) delete[] oldData;
			return true;
		}
		insertInternal(pos, ptr, count, false);
		return true;
	}
	insertInternal(pos, ptr, count, false);
	return true;
}

ARRAY_TEMPLATE int ARRAY_TYPE::remove(int pos, int count) noexcept
{
	if (readOnly()) return 0;
	if (pos < 0) pos += _count;
	if (pos < 0) return 0;
	if (pos < 0 || pos >= _count) return 0;
	if (count < 0) count += _count + 1;
	if (pos + count > _count) count = _count - pos;
	if (count <= 0) return 0;

	if constexpr (linkedArray && IsLinked<T>) clearPtr(_data + pos, count);
	int size = newSize(_count - count);
	if (_size != size)
	{
		_size = size;
		T* newData = new T[_size];
		copyPtr(newData, _data, pos);
		copyPtr(newData + pos, _data + pos + count, _count - pos - count);
		delete[] _data;
		_data = newData;
	}
	else copyPtr(_data + pos, _data + pos + count, _count - pos - count);
	_count -= count;
	return count;
}

ARRAY_TEMPLATE int ARRAY_TYPE::remove(const T& a, int dir) noexcept
{
	if (readOnly()) return 0;
	int res = find(a, 0, _count - 1, dir);
	if (res >= 0) remove(res, 1);
	return res;
}

ARRAY_TEMPLATE int ARRAY_TYPE::find(const T& a, int from, int to, int dir) const noexcept
{
	if (from < 0) from += _count;
	if (to < 0) to += _count;
	if (from < 0) from = 0;
	if (to >= _count) to = _count - 1;
	if (from > to) return -1;
	return findInternal(a, from, to, dir);
}

ARRAY_TEMPLATE int ARRAY_TYPE::findInternal(const T& a, int from, int to, int dir) const noexcept
{
	if constexpr (sortedArray)
	{
		if (_isSorting)
		{
			int pos = indexSortInternal(a, from, to, dir);
			if (pos < 0) pos = -1;
			return pos;
		}
		else
		{
			if (dir >= 0) { for (int i = from; i <= to; i++) if (!compareObj(_data[i], a)) return i; }
			else { for (int i = to; i >= from; i--) if (!compareObj(_data[i], a)) return i; }
		}
	}
	else
	{
		if (dir >= 0) { for (int i = from; i <= to; i++) if (!compareObj(_data[i], a)) return i; }
		else { for (int i = to; i >= from; i--) if (!compareObj(_data[i], a)) return i; }
	}
	return -1;
}

ARRAY_TEMPLATE int ARRAY_TYPE::find(const ARRAY_TYPE& a, int pos, int count, int from, int to, int n, int dir) const noexcept
{
	if (n <= 0) return -1;
	if (count < 0) count += a._count + 1;
	if (count < 0) return -1;
	if (pos < 0) pos += _count;
	if (pos < 0) pos = 0;
	if (pos + count > a._count) return -1;
	if (from < 0) from += _count;
	if (to < 0) to += _count;
	if (from < 0) return -1;
	to += count - 1;
	if (to >= _count) to = _count - 1;
	if (from + count - 1 > to) return -1;
	return findInternal(a._data + pos, count, from, to, n, dir);
}

ARRAY_TEMPLATE int ARRAY_TYPE::find(const T* ptr, int count, int from, int to, int n, int dir) const noexcept
{
	if (!ptr) return -1;
	if (n <= 0 || count <= 0) return -1;
	if (from < 0) from += _count;
	if (to < 0) to += _count;
	if (from < 0) from = 0;
	to += count - 1;
	if (to >= _count) to = _count - count;
	if (from + count - 1 > to) return -1;
	return findInternal(ptr, count, from, to, n, dir);
}

ARRAY_TEMPLATE int ARRAY_TYPE::findInternal(const T* ptr, int count, int from, int to, int n, int dir) const noexcept
{
	while (true)
	{
		int pos = findInternal(ptr[0], from, to, dir);
		if (pos < 0) return -1;
		if (dir >= 0) from = pos; else to = pos;
		if (from > to - count + 1) return -1;
		bool bfind = true;
		for (int i = pos + 1, j = 1; i < pos + count; i++, j++)
		{
			if (compareObj(_data[i], ptr[j]))
			{
				bfind = false;
				break;
			}
		}
		if (bfind && !--n) return pos;
		if (dir >= 0) from++; else to--;
		if (from > to - count + 1) return -1;
	}
	return -1;
}

ARRAY_TEMPLATE int ARRAY_TYPE::indexSort(const T& value, int from, int to, int dir, Compare* cmpFirst) noexcept requires(sortedArray)
{
	if (from < 0) from += _count;
	if (to < 0) to += _count;
	if (from < 0) from = 0;
	if (to > _count) to = _count - 1;
	if (from > to) return -1;
	return indexSortInternal(value, from, to, dir);
}

ARRAY_TEMPLATE int ARRAY_TYPE::indexSortInternal(const T& value, int from, int to, int dir, Compare* cmpFirst) const noexcept requires(sortedArray)
{
	int left = from;
	int right = to;
	Compare* cmpFunc = cmpFirst ? cmpFirst : _compare ? _compare : stdCompare;
	while (left <= right)
	{
		int mid = left + ((right - left) >> 1);
		int cmp = cmpFunc(_data[mid], value);
		if (!cmp)
		{
			if (dir && !_isOnlyUnique)
			{
				if (dir < 0)
				{
					while (true)
					{
						if (++mid > to) return mid;
						if (cmpFunc(_data[mid], value)) return mid;
					}
				}
				else
				{
					while (true)
					{
						if (--mid < from) return mid + 1;
						if (cmpFunc(_data[mid], value)) return mid;
					}
				}
			}
			return mid;
		}
		if (_isAscending ? cmp < 0 : cmp > 0) left = mid + 1; else right = mid - 1;
	}
	return ~left;
}

ARRAY_TEMPLATE void ARRAY_TYPE::sysResize()
{
	if (_count <= 0)
	{
		clear();
		return;
	}

	int size = newSize(_count), ds = size >> 4;
	if (_size < size - (ds << 1) || _size > size + ds)
	{
		_size = size;
		T* newData = new T[_size];
		copyPtr(newData, _data, _count);
		delete[] _data;
		_data = newData;
	}
}

// Вспомогательная функция для добавления hex-цифр
static void appendHexDigitsDirect(Uint32* destData, int& destIndex, Uint32 value, int digits)
{
	for (int i = (digits - 1) * 4; i >= 0; i -= 4)
	{
		Uint32 digit = (value >> i) & 0xF;
		destData[destIndex++] = (digit < 10) ? ('0' + digit) : ('A' + (digit - 10));
	}
}

// Проверка, нужно ли экранировать символ (для дополнительной безопасности)
static bool needsEscape(Uint32 ch)
{
	// Экранируем символы, которые могут быть проблемными в некоторых контекстах
	return (ch < 0x20) ||                 // Управляющие символы
		(ch >= 0x7F && ch <= 0x9F) ||     // C1 control characters  
		(ch == 0x2028) ||                 // Line separator
		(ch == 0x2029) ||                 // Paragraph separator
		(ch >= 0xFFF0 && ch <= 0xFFFF);
}

ustring ustring::toJSON() const noexcept
{
	const Uint32* srcData = data();
	int srcLength = count();

	// Подсчет точной длины результата
	int resultLength = 2; // Начальная и конечная кавычки

	for (int i = 0; i < srcLength; i++)
	{
		Uint32 ch = srcData[i];
		switch (ch)
		{
		case '"':
		case '\\':
		case '/':
		case '\b':
		case '\f':
		case '\n':
		case '\r':
		case '\t':
			resultLength += 2; // \ + символ
			break;
		default:
			if (ch < 0x20) resultLength += 6; // \uXXXX
			else if (needsEscape(ch)) resultLength += 6; // \uXXXX
			else if (ch <= 0xFFFF) resultLength += 1; // Обычный символ (включая русские)
			else if (ch <= 0x10FFFF) resultLength += 12; // \uXXXX\uXXXX
			else resultLength += 6; // \uFFFD
			break;
		}
	}

	// Создаем строку и выделяем память
	ustring result;
	result.length(resultLength); // Выделяем память и устанавливаем размер!
	Uint32* destData = result.data(); // Получаем указатель на массив

	int destIndex = 0;
	destData[destIndex++] = '"'; // Начальная кавычка

	for (int i = 0; i < srcLength; i++)
	{
		Uint32 ch = srcData[i];

		switch (ch)
		{
		case '"':
		case '\\':
		case '/':
			destData[destIndex++] = '\\';
			destData[destIndex++] = ch;
			break;
		case '\b':
			destData[destIndex++] = '\\';
			destData[destIndex++] = 'b';
			break;
		case '\f':
			destData[destIndex++] = '\\';
			destData[destIndex++] = 'f';
			break;
		case '\n':
			destData[destIndex++] = '\\';
			destData[destIndex++] = 'n';
			break;
		case '\r':
			destData[destIndex++] = '\\';
			destData[destIndex++] = 'r';
			break;
		case '\t':
			destData[destIndex++] = '\\';
			destData[destIndex++] = 't';
			break;
		default:
			if (ch < 0x20)
			{
				destData[destIndex++] = '\\';
				destData[destIndex++] = 'u';
				appendHexDigitsDirect(destData, destIndex, ch, 4);
			}
			else if (needsEscape(ch))
			{
				destData[destIndex++] = '\\';
				destData[destIndex++] = 'u';
				appendHexDigitsDirect(destData, destIndex, ch, 4);
			}
			else if (ch <= 0xFFFF)
			{
				destData[destIndex++] = ch;
			}
			else if (ch <= 0x10FFFF)
			{
				Uint32 high = 0xD800 + ((ch - 0x10000) >> 10);
				Uint32 low = 0xDC00 + ((ch - 0x10000) & 0x3FF);

				destData[destIndex++] = '\\';
				destData[destIndex++] = 'u';
				appendHexDigitsDirect(destData, destIndex, high, 4);
				destData[destIndex++] = '\\';
				destData[destIndex++] = 'u';
				appendHexDigitsDirect(destData, destIndex, low, 4);
			}
			else
			{
				destData[destIndex++] = '\\';
				destData[destIndex++] = 'u';
				appendHexDigitsDirect(destData, destIndex, 0xFFFD, 4);
			}
			break;
		}
	}

	destData[destIndex++] = '"'; // Конечная кавычка
	return result;
}

ARRAY_TEMPLATE void ARRAY_TYPE::saveFields(ustring& buffer, int tab, LSArray* classes) const
{
	saveBool(buffer, tab, "isOnlyUnique", _isOnlyUnique);
	if constexpr (nameableClass) saveClass<ustring*>(buffer, tab, "name", _name, classes);
	if constexpr (rootableClass) saveClass<T>(buffer, tab, "root", _root, classes);
	if constexpr (sortedArray)
	{
		saveBool(buffer, tab, "isSorting", _isSorting);
		saveBool(buffer, tab, "isAscending", _isAscending);
		int idx = compareArray.find(_compare);
		saveInt(buffer, tab, "compare", idx);
	}
	saveBool(buffer, tab, "isFilling", _isFilling);
	saveBool(buffer, tab, "readOnly", _readOnly);
	if constexpr (std::is_class_v<std::remove_pointer_t<T>> || std::is_class_v<T>) saveClass<T>(buffer, tab, "fill", _fill, classes);
	else if constexpr (sizeof(T) == 8) savePointer(buffer, tab, "fill", _fill);
	else if constexpr (sizeof(T) == 1) saveUInt(buffer, tab, "fill", (Uint32)*(unsigned char*)&_fill);
	else if constexpr (sizeof(T) == 2) saveUInt(buffer, tab, "fill", (Uint32)*(uint16_t*)&_fill);
	else if constexpr (sizeof(T) == 4) saveUInt(buffer, tab, "fill", *(Uint32*)&_fill);
	else
	{
		Data d;
		d.insert(0, (char*)&_fill, sizeof(T));
		d.saveFields(buffer, tab, classes);
	}
	saveInt(buffer, tab, "count", _count);
	savePtr<T>(buffer, tab, _data, _count, classes);
}

ARRAY_TEMPLATE bool ARRAY_TYPE::loadFields(JSONData* data, LS2Array* classes)
{
	clear();
	if (!loadBool(_isOnlyUnique, data, "isOnlyUnique")) return false;
	if constexpr (nameableClass) 
	{ 
		ustring* n;
		if (!loadClass<ustring*>(n, data, "name", classes)) return false; 
		tagSet(&_name, n);
	}
	if constexpr (rootableClass)
	{
		T r;
		if (!loadClass<T>(r, data, "root", classes)) return false;
		_root = r;
	}
	if constexpr (sortedArray)
	{
		if (!loadBool(_isSorting, data, "isSorting")) return false;
		if (!loadBool(_isAscending, data, "isAscending")) return false;
		int idx;
		if (!loadInt(idx, data, "compare")) return false;
		if (idx < 0 || idx >= compareArray.count()) _compare = nullptr; else _compare = (Compare*)(compareArray.at(idx).classCompare());
	}
	if (!loadBool(_isFilling, data, "isFilling")) return false;
	if (!loadBool(_readOnly, data, "readOnly")) return false;
	if constexpr (std::is_class_v<std::remove_pointer_t<T>> || std::is_class_v<T>)
	{
		T f;
		if (!loadClass<T>(f, data, "fill", classes)) return false;
		if constexpr (linkedArray && IsLinked<T>) tagSet(&_fill, f);
	}
	else if constexpr (sizeof(T) == 8)
	{ 
		void* p;
		if (!loadPointer(p, data, "fill")) return false;
		_fill = *(T*)&p;
	}
	else if constexpr (sizeof(T) == 1) { Uint32 x; if (!loadUInt(x, data, "fill")) return false; *(unsigned char*)&_fill = (unsigned char)x; }
	else if constexpr (sizeof(T) == 2) { Uint32 x; if (!loadUInt(x, data, "fill")) return false; *(uint16_t*)&_fill = (uint16_t)x; }
	else if constexpr (sizeof(T) == 4) { if (!loadUInt(_fill, data, "fill")) return false; }
	else
	{
		Data d;
		if(!d.loadFields(data, classes))return false;
		d.getdata(0, (char*)&_fill, sizeof(_fill));
	}
	int c;
	if (!loadInt(c, data, "count")) return false;
	length(c);
	if (!loadPtr<T>(_data, _count, data, "data", classes))
	{
		delete _data;
		_data = nullptr;
		_count = 0;
		_size = 0;
		return false;
	}
	if constexpr(linkedArray && IsLinked<T>) initPtr(_data, _count);
	return true;
}

