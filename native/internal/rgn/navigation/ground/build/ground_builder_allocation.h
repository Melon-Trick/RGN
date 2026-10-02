//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#ifndef RGN_GROUND_BUILD_ALLOCATION_H
#define RGN_GROUND_BUILD_ALLOCATION_H

#include "ground_builder_assertions.h"

#include <stdlib.h>
#include <stdint.h>
#include <utility>

/// Provides hint values to the memory allocator on how long the
/// memory is expected to be used.
enum rgnGroundBuildAllocHint
{
	RGN_GROUND_BUILD_ALLOC_PERM,		///< Memory will persist after a function call.
	RGN_GROUND_BUILD_ALLOC_TEMP		///< Memory used temporarily within a function.
};

/// A memory allocation function.
/// @param[in]    size  The size, in bytes of memory, to allocate.
/// @param[in]    hint  A hint to the allocator on how long the memory is expected to be in use.
/// @return A pointer to the beginning of the allocated memory block, or null if the allocation failed.
/// @see rgnGroundBuildAllocSetCustom
typedef void* (rgnGroundBuildAllocFunc)(size_t size, rgnGroundBuildAllocHint hint);

/// A memory deallocation function.
/// @param[in]    ptr  A pointer to a memory block previously allocated using #rgnGroundBuildAllocFunc.
/// @see rgnGroundBuildAllocSetCustom
typedef void (rgnGroundBuildFreeFunc)(void* ptr);

/// Sets the base custom allocation functions to be used by RGN Ground Builder.
/// @param[in]    allocFunc  The memory allocation function to be used by #rgnGroundBuildAlloc
/// @param[in]    freeFunc   The memory de-allocation function to be used by #rgnGroundBuildFree
/// @see rgnGroundBuildAlloc, rgnGroundBuildFree
void rgnGroundBuildAllocSetCustom(rgnGroundBuildAllocFunc *allocFunc, rgnGroundBuildFreeFunc *freeFunc);

/// Allocates a memory block.
/// @param[in]    size  The size, in bytes of memory, to allocate.
/// @param[in]    hint  A hint to the allocator on how long the memory is expected to be in use.
/// @return A pointer to the beginning of the allocated memory block, or null if the allocation failed.
/// @see rgnGroundBuildFree, rgnGroundBuildAllocSetCustom
void* rgnGroundBuildAlloc(size_t size, rgnGroundBuildAllocHint hint);

/// Deallocates a memory block.  If @p ptr is NULL, this does nothing.
/// @warning This function leaves the value of @p ptr unchanged.  So it still
/// points to the same (now invalid) location, and not to null.
/// @param[in]    ptr  A pointer to a memory block previously allocated using #rgnGroundBuildAlloc.
/// @see rgnGroundBuildAlloc, rgnGroundBuildAllocSetCustom
void rgnGroundBuildFree(void* ptr);

/// An implementation of operator new usable for placement new. The default one is part of STL (which we don't use).
/// rgnGroundBuildNewTag is a dummy type used to differentiate our operator from the STL one, in case users import both RGN Ground Builder
/// and STL.
struct rgnGroundBuildNewTag {};
inline void* operator new(size_t, const rgnGroundBuildNewTag&, void* p) { return p; }
inline void operator delete(void*, const rgnGroundBuildNewTag&, void*) {}

/// Signed to avoid warnings when comparing to int loop indexes, and common error with comparing to zero.
/// MSVC2010 has a bug where ssize_t is unsigned (!!!).
typedef intptr_t rgnGroundBuildSizeType;
#define RGN_GROUND_BUILD_SIZE_MAX INTPTR_MAX

/// Macros to hint to the compiler about the likeliest branch. Please add a benchmark that demonstrates a performance
/// improvement before introducing use cases.
#if defined(__GNUC__) || defined(__clang__)
#define rgnGroundBuildLikely(x) __builtin_expect((x), true)
#define rgnGroundBuildUnlikely(x) __builtin_expect((x), false)
#else
#define rgnGroundBuildLikely(x) (x)
#define rgnGroundBuildUnlikely(x) (x)
#endif

/// Variable-sized storage type. Mimics the interface of std::vector<T> with some notable differences:
///  * Uses rgnGroundBuildAlloc()/rgnGroundBuildFree() to handle storage.
///  * No support for a custom allocator.
///  * Uses signed size instead of size_t to avoid warnings in for loops: "for (int i = 0; i < foo.size(); i++)"
///  * Omits methods of limited utility: insert/erase, (bad performance), at (we don't use exceptions), operator=.
///  * assign() and the pre-sizing constructor follow C++11 semantics -- they don't construct a temporary if no value is provided.
///  * push_back() and resize() support adding values from the current vector. Range-based constructors and assign(begin, end) do not.
///  * No specialization for bool.
template <typename T, rgnGroundBuildAllocHint H>
class rgnGroundBuildVectorBase
{
	rgnGroundBuildSizeType m_size;
	rgnGroundBuildSizeType m_cap;
	T* m_data;
	// Constructs a T at the give address with either the copy constructor or the default.
	static void construct(T* p, const T& v) { ::new(rgnGroundBuildNewTag(), static_cast<void*>(p)) T(v); }
	static void construct(T* p) { ::new(rgnGroundBuildNewTag(), static_cast<void*>(p)) T; }
	static void construct_range(T* begin, T* end);
	static void construct_range(T* begin, T* end, const T& value);
	static void copy_range(T* dst, const T* begin, const T* end);
	void destroy_range(rgnGroundBuildSizeType begin, rgnGroundBuildSizeType end);
	// Creates an array of the given size, copies all of this vector's data into it, and returns it.
	T* allocate_and_copy(rgnGroundBuildSizeType size);
	void resize_impl(rgnGroundBuildSizeType size, const T* value);
	// Requires: min_capacity > m_cap.
	rgnGroundBuildSizeType get_new_capacity(rgnGroundBuildSizeType min_capacity);
 public:
	typedef rgnGroundBuildSizeType size_type;
	typedef T value_type;

	rgnGroundBuildVectorBase() : m_size(0), m_cap(0), m_data(nullptr) {}
	rgnGroundBuildVectorBase(const rgnGroundBuildVectorBase<T, H>& other) : m_size(0), m_cap(0), m_data(0) { assign(other.begin(), other.end()); }
	explicit rgnGroundBuildVectorBase(rgnGroundBuildSizeType count) : m_size(0), m_cap(0), m_data(0) { resize(count); }
	rgnGroundBuildVectorBase(rgnGroundBuildSizeType count, const T& value) : m_size(0), m_cap(0), m_data(0) { resize(count, value); }
	rgnGroundBuildVectorBase(const T* begin, const T* end) : m_size(0), m_cap(0), m_data(0) { assign(begin, end); }
	~rgnGroundBuildVectorBase() { destroy_range(0, m_size); rgnGroundBuildFree(m_data); }
	rgnGroundBuildVectorBase(rgnGroundBuildVectorBase&&) = delete;
	rgnGroundBuildVectorBase& operator=(rgnGroundBuildVectorBase&&) = delete;

	// Unlike in std::vector, we return a bool to indicate whether the alloc was successful.
	bool reserve(rgnGroundBuildSizeType count);

	void assign(rgnGroundBuildSizeType count, const T& value) { clear(); resize(count, value); }
	void assign(const T* begin, const T* end);

	void resize(rgnGroundBuildSizeType size) { resize_impl(size, NULL); }
	void resize(rgnGroundBuildSizeType size, const T& value) { resize_impl(size, &value); }
	// Not implemented as resize(0) because resize requires T to be default-constructible.
	void clear() { destroy_range(0, m_size); m_size = 0; }

	void push_back(const T& value);
	void pop_back() { rgnGroundBuildAssert(m_size > 0); back().~T(); m_size--; }

	rgnGroundBuildSizeType size() const { return m_size; }
	rgnGroundBuildSizeType capacity() const { return m_cap; }
	bool empty() const { return size() == 0; }

	const T& operator[](rgnGroundBuildSizeType i) const { const bool valid = i >= 0 && i < m_size; rgnGroundBuildAssert(valid); return m_data[i]; }
	T& operator[](rgnGroundBuildSizeType i) { const bool valid = i >= 0 && i < m_size; rgnGroundBuildAssert(valid); return m_data[i]; }

	const T& front() const { rgnGroundBuildAssert(m_size); return m_data[0]; }
	T& front() { rgnGroundBuildAssert(m_size); return m_data[0]; }
	const T& back() const { rgnGroundBuildAssert(m_size); return m_data[m_size - 1]; }
	T& back() { rgnGroundBuildAssert(m_size); return m_data[m_size - 1]; }
	const T* data() const { return m_data; }
	T* data() { return m_data; }

	T* begin() { return m_data; }
	T* end() { return m_data + m_size; }
	const T* begin() const { return m_data; }
	const T* end() const { return m_data + m_size; }

	void swap(rgnGroundBuildVectorBase<T, H>& other) noexcept;

	// Explicitly deleted.
	rgnGroundBuildVectorBase& operator=(const rgnGroundBuildVectorBase<T, H>& other) = delete;
};

template<typename T, rgnGroundBuildAllocHint H>
bool rgnGroundBuildVectorBase<T, H>::reserve(rgnGroundBuildSizeType count)
{
	if (count <= m_cap)
	{
		return true;
	}

	T* new_data = allocate_and_copy(count);
	if (!new_data)
	{
	  return false;
	}

	destroy_range(0, m_size);
	rgnGroundBuildFree(m_data);
	m_data = new_data;
	m_cap = count;
	return true;
}

template <typename T, rgnGroundBuildAllocHint H>
T* rgnGroundBuildVectorBase<T, H>::allocate_and_copy(rgnGroundBuildSizeType size)
{
	if (size < 0 || size > RGN_GROUND_BUILD_SIZE_MAX / static_cast<rgnGroundBuildSizeType>(sizeof(T)))
		return nullptr;
	T* new_data = static_cast<T*>(rgnGroundBuildAlloc(sizeof(T) * static_cast<size_t>(size), H));
	if (new_data)
	{
		copy_range(new_data, m_data, m_data + m_size);
	}
	return new_data;
}

template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::assign(const T* begin, const T* end)
{
	clear();
	reserve(end - begin);
	m_size = end - begin;
	copy_range(m_data, begin, end);
}

template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::push_back(const T& value)
{
	// rgnGroundBuildLikely increases performance by ~50% on BM_rcVector_PushPreallocated,
	// and by ~2-5% on BM_rcVector_Push.
	if (rgnGroundBuildLikely(m_size < m_cap))
	{
		construct(m_data + m_size++, value);
		return;
	}

	const rgnGroundBuildSizeType new_cap = get_new_capacity(m_cap + 1);
	T* data = allocate_and_copy(new_cap);
	// construct between allocate and destroy+free in case value is
	// in this vector.
	construct(data + m_size, value);
	destroy_range(0, m_size);
	m_size++;
	m_cap = new_cap;
	rgnGroundBuildFree(m_data);
	m_data = data;
}

template <typename T, rgnGroundBuildAllocHint H>
rgnGroundBuildSizeType rgnGroundBuildVectorBase<T, H>::get_new_capacity(rgnGroundBuildSizeType min_capacity)
{
	rgnGroundBuildAssert(min_capacity <= RGN_GROUND_BUILD_SIZE_MAX);
	if (rgnGroundBuildUnlikely(m_cap >= RGN_GROUND_BUILD_SIZE_MAX / 2))
	{
		return RGN_GROUND_BUILD_SIZE_MAX;
	}
	return 2 * m_cap > min_capacity ? 2 * m_cap : min_capacity;
}

template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::resize_impl(rgnGroundBuildSizeType size, const T* value)
{
	if (size < m_size)
	{
		destroy_range(size, m_size);
		m_size = size;
	}
	else if (size > m_size)
	{
		if (size <= m_cap)
		{
			if (value)
			{
				construct_range(m_data + m_size, m_data + size, *value);
			}
			else
			{
				construct_range(m_data + m_size, m_data + size);
			}
			m_size = size;
		}
		else
		{
			const rgnGroundBuildSizeType new_cap = get_new_capacity(size);
			T* new_data = allocate_and_copy(new_cap);
			// We defer deconstructing/freeing old data until after constructing
			// new elements in case "value" is there.
			if (value)
			{
				construct_range(new_data + m_size, new_data + size, *value);
			}
			else
			{
				construct_range(new_data + m_size, new_data + size);
			}
			destroy_range(0, m_size);
			rgnGroundBuildFree(m_data);
			m_data = new_data;
			m_cap = new_cap;
			m_size = size;
		}
	}
}

template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::swap(rgnGroundBuildVectorBase<T, H>& other) noexcept
{
	using std::swap;
	swap(m_cap, other.m_cap);
	swap(m_size, other.m_size);
	swap(m_data, other.m_data);
}

// static
template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::construct_range(T* begin, T* end)
{
	for (T* p = begin; p < end; p++)
	{
		construct(p);
	}
}

// static
template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::construct_range(T* begin, T* end, const T& value)
{
	for (T* p = begin; p < end; p++)
	{
		construct(p, value);
	}
}

// static
template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::copy_range(T* dst, const T* begin, const T* end)
{
	for (rgnGroundBuildSizeType i = 0 ; i < end - begin; i++)
	{
		construct(dst + i, begin[i]);
	}
}

template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::destroy_range(rgnGroundBuildSizeType begin, rgnGroundBuildSizeType end)
{
	for (rgnGroundBuildSizeType i = begin; i < end; i++)
	{
		m_data[i].~T();
	}
}

template <typename T>
class rgnGroundBuildTempVector : public rgnGroundBuildVectorBase<T, RGN_GROUND_BUILD_ALLOC_TEMP>
{
	typedef rgnGroundBuildVectorBase<T, RGN_GROUND_BUILD_ALLOC_TEMP> Base;
public:
	rgnGroundBuildTempVector() : Base() {}
	explicit rgnGroundBuildTempVector(rgnGroundBuildSizeType size) : Base(size) {}
	rgnGroundBuildTempVector(rgnGroundBuildSizeType size, const T& value) : Base(size, value) {}
	rgnGroundBuildTempVector(const rgnGroundBuildTempVector<T>& other) : Base(other) {}
	rgnGroundBuildTempVector(const T* begin, const T* end) : Base(begin, end) {}
	~rgnGroundBuildTempVector() = default;
	rgnGroundBuildTempVector& operator=(const rgnGroundBuildTempVector&) = delete;
	rgnGroundBuildTempVector(rgnGroundBuildTempVector&&) = delete;
	rgnGroundBuildTempVector& operator=(rgnGroundBuildTempVector&&) = delete;
};

template <typename T>
class rgnGroundBuildPermVector : public rgnGroundBuildVectorBase<T, RGN_GROUND_BUILD_ALLOC_PERM>
{
	typedef rgnGroundBuildVectorBase<T, RGN_GROUND_BUILD_ALLOC_PERM> Base;
public:
	rgnGroundBuildPermVector() : Base() {}
	explicit rgnGroundBuildPermVector(rgnGroundBuildSizeType size) : Base(size) {}
	rgnGroundBuildPermVector(rgnGroundBuildSizeType size, const T& value) : Base(size, value) {}
	rgnGroundBuildPermVector(const rgnGroundBuildPermVector<T>& other) : Base(other) {}
	rgnGroundBuildPermVector(const T* begin, const T* end) : Base(begin, end) {}
	~rgnGroundBuildPermVector() = default;
	rgnGroundBuildPermVector& operator=(const rgnGroundBuildPermVector&) = delete;
	rgnGroundBuildPermVector(rgnGroundBuildPermVector&&) = delete;
	rgnGroundBuildPermVector& operator=(rgnGroundBuildPermVector&&) = delete;
};

/// A simple helper class used to delete an array when it goes out of scope.
/// @note This class is rarely if ever used by the end user.
template<class T> class rgnGroundBuildScopedDelete final
{
public:
	/// Constructs an instance with a null pointer.
	rgnGroundBuildScopedDelete() = default;

	/// Constructs an instance with the specified pointer.
	///  @param[in]		p	An pointer to an allocated array.
	explicit rgnGroundBuildScopedDelete(T* p) noexcept : ptr(p) {}
	~rgnGroundBuildScopedDelete() { rgnGroundBuildFree(ptr); }
	rgnGroundBuildScopedDelete(const rgnGroundBuildScopedDelete&) = delete;
	rgnGroundBuildScopedDelete& operator=(const rgnGroundBuildScopedDelete&) = delete;
	rgnGroundBuildScopedDelete(rgnGroundBuildScopedDelete&&) = delete;
	rgnGroundBuildScopedDelete& operator=(rgnGroundBuildScopedDelete&&) = delete;

	/// The root array pointer.
	///  @return The root array pointer.
	operator T*() const noexcept { return ptr; }

	/// Transfers ownership of the allocation to the caller.
	[[nodiscard]] T* release() noexcept
	{
		T* const released = ptr;
		ptr = nullptr;
		return released;
	}

private:
	T* ptr{};
};

#endif
