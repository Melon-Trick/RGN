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

// Private storage failure, caught at the existing bool-returning Ground build
// boundaries. It is distinct from a geometric refusal and from exceptions raised
// by host callbacks or element types. No marker may cross the public provider.
struct rgnGroundBuildStorageFailure final {};

/// Allocator-backed, signed-size storage. reserve() returns false on owned storage
/// failure; allocating constructors and void mutators throw the private marker.
/// Every operation preserves live values/size/capacity on failure. Copies are deep;
/// source references and valid ranges may alias this vector. Empty null ranges are
/// valid; other ranges must belong to one array in increasing address order.
/// Elements must have non-throwing destructors; borrowed allocation/free callbacks
/// must remain compatible and free must not throw. Default elements are initialized.
/// No move/assignment, bool specialization, implicit retry or retained global state.
template <typename T, rgnGroundBuildAllocHint H>
class rgnGroundBuildVectorBase
{
    rgnGroundBuildSizeType m_size{};
    rgnGroundBuildSizeType m_cap{};
    T* m_data{};

    static constexpr rgnGroundBuildSizeType maximum =
        RGN_GROUND_BUILD_SIZE_MAX / static_cast<rgnGroundBuildSizeType>(sizeof(T));
    static void validate(rgnGroundBuildSizeType count) {
        if (count < 0 || count > maximum)
            throw rgnGroundBuildStorageFailure{};
    }
    static void construct(T* p, const T& value) {
        ::new(rgnGroundBuildNewTag(), static_cast<void*>(p)) T(value);
    }
    static void construct(T* p) {
        ::new(rgnGroundBuildNewTag(), static_cast<void*>(p)) T();
    }
    static void destroy(T* data, rgnGroundBuildSizeType count) noexcept {
        for (rgnGroundBuildSizeType i = 0; i < count; ++i)
            data[i].~T();
    }

    // One operation owns uncommitted storage and exactly the elements successfully
    // constructed in it. A throwing nested vector copy also unwinds this owner.
    // A borrowed tail rolls back only appended elements, never the old live prefix.
    struct Pending final {
        T* data;
        rgnGroundBuildSizeType count{};
        bool owns;
        explicit Pending(rgnGroundBuildSizeType capacity) : data(nullptr), owns(true) {
            validate(capacity);
            if (capacity != 0) {
                data = static_cast<T*>(rgnGroundBuildAlloc(
                    sizeof(T) * static_cast<size_t>(capacity), H));
                if (!data)
                    throw rgnGroundBuildStorageFailure{};
            }
        }
        explicit Pending(T* tail) noexcept : data(tail), owns(false) {}
        ~Pending() {
            destroy(data, count);
            if (owns)
                rgnGroundBuildFree(data);
        }
        Pending(const Pending&) = delete;
        Pending& operator=(const Pending&) = delete;
        Pending(Pending&&) = delete;
        Pending& operator=(Pending&&) = delete;
        void append(const T& value) {
            construct(data + count, value);
            ++count;
        }
        void append() {
            construct(data + count);
            ++count;
        }
        void copy(const T* source, rgnGroundBuildSizeType size) {
            for (rgnGroundBuildSizeType i = 0; i < size; ++i)
                append(source[i]);
        }
        T* release() noexcept {
            T* result = data;
            data = nullptr;
            count = 0;
            owns = false;
            return result;
        }
    };
    void commit(Pending& pending, rgnGroundBuildSizeType capacity) noexcept {
        const auto size = pending.count;
        destroy(m_data, m_size);
        rgnGroundBuildFree(m_data);
        m_data = pending.release();
        m_cap = capacity;
        m_size = size;
    }
    rgnGroundBuildSizeType get_new_capacity(rgnGroundBuildSizeType minimum) const {
        validate(minimum);
        const auto doubled = m_cap > maximum / 2 ? maximum : 2 * m_cap;
        return doubled > minimum ? doubled : minimum;
    }
    void resize_impl(rgnGroundBuildSizeType size, const T* value);

public:
    typedef rgnGroundBuildSizeType size_type;
    typedef T value_type;
    rgnGroundBuildVectorBase() = default;
    rgnGroundBuildVectorBase(const rgnGroundBuildVectorBase& other) {
        assign(other.begin(), other.end());
    }
    explicit rgnGroundBuildVectorBase(size_type count) { resize(count); }
    rgnGroundBuildVectorBase(size_type count, const T& value) { resize(count, value); }
    rgnGroundBuildVectorBase(const T* begin, const T* end) { assign(begin, end); }
    ~rgnGroundBuildVectorBase() { destroy(m_data, m_size); rgnGroundBuildFree(m_data); }
    rgnGroundBuildVectorBase(rgnGroundBuildVectorBase&&) = delete;
    rgnGroundBuildVectorBase& operator=(rgnGroundBuildVectorBase&&) = delete;
    rgnGroundBuildVectorBase& operator=(const rgnGroundBuildVectorBase&) = delete;

    bool reserve(size_type count);
    void assign(size_type count, const T& value);
    void assign(const T* begin, const T* end);
    void resize(size_type size) { resize_impl(size, nullptr); }
    void resize(size_type size, const T& value) { resize_impl(size, &value); }
    void clear() noexcept { destroy(m_data, m_size); m_size = 0; }
    void push_back(const T& value);
    void pop_back() { rgnGroundBuildAssert(m_size > 0); back().~T(); --m_size; }
    size_type size() const { return m_size; }
    size_type capacity() const { return m_cap; }
    bool empty() const { return m_size == 0; }
    const T& operator[](size_type i) const {
        const bool valid = i >= 0 && i < m_size; rgnGroundBuildAssert(valid); return m_data[i];
    }
    T& operator[](size_type i) {
        const bool valid = i >= 0 && i < m_size; rgnGroundBuildAssert(valid); return m_data[i];
    }
    const T& front() const { rgnGroundBuildAssert(m_size); return m_data[0]; }
    T& front() { rgnGroundBuildAssert(m_size); return m_data[0]; }
    const T& back() const { rgnGroundBuildAssert(m_size); return m_data[m_size - 1]; }
    T& back() { rgnGroundBuildAssert(m_size); return m_data[m_size - 1]; }
    const T* data() const { return m_data; }
    T* data() { return m_data; }
    T* begin() { return m_data; }
    T* end() { return m_size == 0 ? m_data : m_data + m_size; }
    const T* begin() const { return m_data; }
    const T* end() const { return m_size == 0 ? m_data : m_data + m_size; }
    void swap(rgnGroundBuildVectorBase& other) noexcept {
        using std::swap;
        swap(m_cap, other.m_cap); swap(m_size, other.m_size); swap(m_data, other.m_data);
    }
};

// For n live elements and capacity c, reserve is O(n) copies/destructions and
// O(c) candidate storage, with old+new blocks live until commit; no work at c<=cap.
// Growth keeps the historical doubling policy, bounded by representable bytes.
// push_back is amortized O(1) copies, O(n) on growth; resize adds O(k) constructions
// for k appended elements plus O(n) copying only on growth. Initialization is now
// explicit so future growth never copies indeterminate scalars. These are safety
// contracts, not claimed speedups. Element/callback/allocation/free costs excluded.
template <typename T, rgnGroundBuildAllocHint H>
bool rgnGroundBuildVectorBase<T, H>::reserve(size_type count)
{
    try {
        validate(count);
        if (count <= m_cap)
            return true;
        Pending pending(count);
        pending.copy(m_data, m_size);
        commit(pending, count);
        return true;
    } catch (const rgnGroundBuildStorageFailure&) {
        return false;
    }
}

template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::push_back(const T& value)
{
    if (m_size < m_cap) {
        construct(m_data + m_size, value);
        ++m_size;
        return;
    }
    if (m_size == maximum)
        throw rgnGroundBuildStorageFailure{};
    const auto capacity = get_new_capacity(m_size + 1);
    Pending pending(capacity);
    pending.copy(m_data, m_size);
    pending.append(value); // The old block is still live for self-aliasing values.
    commit(pending, capacity);
}

template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::resize_impl(size_type size, const T* value)
{
    validate(size);
    if (size <= m_size) {
        destroy(size == 0 ? m_data : m_data + size, m_size - size);
        m_size = size;
        return;
    }
    const bool grow = size > m_cap;
    const auto capacity = grow ? get_new_capacity(size) : m_cap;
    // The pending tail borrows its address when capacity is already sufficient.
    // No allocation occurs in that branch; only new elements unwind on failure.
    Pending pending = grow ? Pending(capacity) : Pending(m_data + m_size);
    if (grow)
        pending.copy(m_data, m_size);
    const auto needed = grow ? size : size - m_size;
    while (pending.count < needed) {
        if (value)
            pending.append(*value);
        else
            pending.append();
    }
    if (grow)
        commit(pending, capacity);
    else {
        pending.release();
        m_size = size;
    }
}

// Assignment prepares a separate block even when the old capacity is sufficient:
// O(k+n) construction/destruction for k source/n old values, O(max(cap,k)) extra
// storage during the transaction. This preserves aliasing and rollback without
// requiring throwing element assignment. Empty assignment reuses the old block.
// Existing production uses range assignment through deep-copy constructors only;
// no CPU improvement or constant-allocation assignment is claimed.
template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::assign(size_type count, const T& value)
{
    validate(count);
    if (count == 0) { clear(); return; }
    const auto capacity = count > m_cap ? count : m_cap;
    Pending pending(capacity);
    for (size_type i = 0; i < count; ++i)
        pending.append(value);
    commit(pending, capacity);
}

template <typename T, rgnGroundBuildAllocHint H>
void rgnGroundBuildVectorBase<T, H>::assign(const T* begin, const T* end)
{
    if (begin == end) { clear(); return; }
    const auto count = end - begin; // Nonempty ranges obey the documented array contract.
    validate(count);
    const auto capacity = count > m_cap ? count : m_cap;
    Pending pending(capacity);
    pending.copy(begin, count);
    commit(pending, capacity);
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
