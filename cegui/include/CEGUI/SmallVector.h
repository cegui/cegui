/***************************************************************************
 *   Copyright (C) 2004 - 2027 Paul D Turner & The CEGUI Development Team
 *   Copyright (C) 2027 Florian Richter
 *
 *   Permission is hereby granted, free of charge, to any person obtaining
 *   a copy of this software and associated documentation files (the
 *   "Software"), to deal in the Software without restriction, including
 *   without limitation the rights to use, copy, modify, merge, publish,
 *   distribute, sublicense, and/or sell copies of the Software, and to
 *   permit persons to whom the Software is furnished to do so, subject to
 *   the following conditions:
 *
 *   The above copyright notice and this permission notice shall be
 *   included in all copies or substantial portions of the Software.
 *
 *   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 *   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 *   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 *   IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
 *   OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 *   OTHER DEALINGS IN THE SOFTWARE.
 ***************************************************************************/
#ifndef _CEGUISmallVector_h_
#define _CEGUISmallVector_h_

#include <cstddef>
#include <iterator>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

namespace CEGUI
{

//! Stack-backed vector that spills to heap storage past InlineCapacity.
template <typename T, size_t InlineCapacity = 16>
class SmallVector
{
    static_assert(InlineCapacity > 0, "InlineCapacity must be greater than zero");

public:
    using value_type = T;
    using iterator = T*;
    using const_iterator = const T*;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    SmallVector() = default;
    SmallVector(const SmallVector&) = delete;
    SmallVector& operator=(const SmallVector&) = delete;

    ~SmallVector()
    {
        destroyElements();
        if (d_data != inlineData())
            delete[] reinterpret_cast<RawSlot*>(d_data);
    }

    SmallVector(size_t count, const T& value)
    {
        reserve(count);
        std::uninitialized_fill_n(d_data, count, value);
        d_size = count;
    }

    explicit SmallVector(const std::vector<T>& source)
    {
        const size_t count = source.size();
        if (count == 0)
            return;
        reserve(count);
        std::uninitialized_copy_n(source.data(), count, d_data);
        d_size = count;
    }

    void reserve(size_t newCapacity)
    {
        if (newCapacity <= d_capacity)
            return;
        std::unique_ptr<RawSlot[]> next(new RawSlot[newCapacity]);
        T* const nextData = reinterpret_cast<T*>(next.get());
        std::uninitialized_move_n(d_data, d_size, nextData);
        destroyElements();
        if (d_data != inlineData())
            delete[] reinterpret_cast<RawSlot*>(d_data);
        next.release();
        d_data = nextData;
        d_capacity = newCapacity;
    }

    void push_back(const T& value)
    {
        if (d_size == d_capacity)
        {
            // Copy before reallocating because value may reference an element in SmallVector.
            T copy(value);
            reserve(d_capacity * 2);
            ::new (static_cast<void*>(d_data + d_size)) T(std::move(copy));
        }
        else
        {
            ::new (static_cast<void*>(d_data + d_size)) T(value);
        }
        ++d_size;
    }

    void push_back(T&& value)
    {
        if (d_size == d_capacity)
        {
            T moved(std::move(value));
            reserve(d_capacity * 2);
            ::new (static_cast<void*>(d_data + d_size)) T(std::move(moved));
        }
        else
        {
            ::new (static_cast<void*>(d_data + d_size)) T(std::move(value));
        }
        ++d_size;
    }

    template <typename... Args>
    T& emplace_back(Args&&... args)
    {
        if (d_size == d_capacity)
            reserve(d_capacity * 2);
        T* const slot = ::new (static_cast<void*>(d_data + d_size)) T(std::forward<Args>(args)...);
        ++d_size;
        return *slot;
    }

    void pop_back()
    {
        --d_size;
        if constexpr (!std::is_trivially_destructible_v<T>)
            d_data[d_size].~T();
    }

    void clear()
    {
        destroyElements();
        d_size = 0;
    }

    size_t size() const { return d_size; }
    size_t capacity() const { return d_capacity; }
    bool empty() const { return d_size == 0; }

    T* data() { return d_data; }
    const T* data() const { return d_data; }

    T& operator[](size_t index) { return d_data[index]; }
    const T& operator[](size_t index) const { return d_data[index]; }

    T& back() { return d_data[d_size - 1]; }
    const T& back() const { return d_data[d_size - 1]; }

    iterator begin() { return d_data; }
    iterator end() { return d_data + d_size; }
    const_iterator begin() const { return d_data; }
    const_iterator end() const { return d_data + d_size; }
    const_iterator cbegin() const { return d_data; }
    const_iterator cend() const { return d_data + d_size; }

    reverse_iterator rbegin() { return reverse_iterator(end()); }
    reverse_iterator rend() { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }

private:
    struct RawSlot
    {
        alignas(T) unsigned char bytes[sizeof(T)];
        // Skip zero-initializing raw storage because elements are placement-constructed on demand.
        RawSlot() noexcept {}
    };

    T* inlineData() { return reinterpret_cast<T*>(d_inline); }

    void destroyElements()
    {
        if constexpr (!std::is_trivially_destructible_v<T>)
            std::destroy_n(d_data, d_size);
    }

    RawSlot d_inline[InlineCapacity];
    T* d_data = inlineData();
    size_t d_size = 0;
    size_t d_capacity = InlineCapacity;
};

template <typename T>
SmallVector(const std::vector<T>&) -> SmallVector<T, 16>;

} // End of CEGUI namespace section

#endif
