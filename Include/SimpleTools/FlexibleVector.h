#ifndef _FLEXIBLEVECTOR_H_
#define _FLEXIBLEVECTOR_H_

#include <SimpleTools/SimpleTools.h>
#include <array>
#include <cstddef>
#include <memory_resource>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Small vector wrapper for hot paths: either fixed-capacity in-object storage
// (MaxPreallocatedElements > 0) or ordinary heap-backed behavior (== 0).
template <typename T, std::size_t MaxPreallocatedElements = 0>
class FlexibleVector
{
   public:
    static_assert(!std::is_same_v<T, bool>,
                  "FlexibleVector<bool> is not supported. Use uint8_t (or another non-bool type) for flag vectors.");

    using value_type = T;
    using size_type = std::size_t;
    using iterator = typename std::pmr::vector<T>::iterator;
    using const_iterator = typename std::pmr::vector<T>::const_iterator;

    FlexibleVector()
        : m_inlineBuffer{},
          m_stackResource(m_inlineBuffer.data(), m_inlineBuffer.size(), std::pmr::null_memory_resource()),
          m_vector(kUsesPreallocatedStorage ? &m_stackResource : std::pmr::new_delete_resource())
    {
        // Fixed-capacity mode reserves once and then rejects growth beyond template max.
        if constexpr (kUsesPreallocatedStorage)
        {
            m_vector.reserve(MaxPreallocatedElements);
        }
    }

    void clear() noexcept { m_vector.clear(); }

    void reserve(size_type count)
    {
        EnsureCapacityFor(count);
        m_vector.reserve(count);
    }

    void resize(size_type count)
    {
        EnsureCapacityFor(count);
        m_vector.resize(count);
    }

    void resize(size_type count, const T& value)
    {
        EnsureCapacityFor(count);
        m_vector.resize(count, value);
    }

    void assign(size_type count, const T& value)
    {
        EnsureCapacityFor(count);
        m_vector.assign(count, value);
    }

    void push_back(const T& value)
    {
        EnsureCapacityFor(m_vector.size() + 1);
        m_vector.push_back(value);
    }

    void push_back(T&& value)
    {
        EnsureCapacityFor(m_vector.size() + 1);
        m_vector.push_back(std::move(value));
    }

    template <typename... Args>
    T& emplace_back(Args&&... args)
    {
        EnsureCapacityFor(m_vector.size() + 1);
        return m_vector.emplace_back(std::forward<Args>(args)...);
    }

    [[nodiscard]] bool empty() const noexcept { return m_vector.empty(); }

    [[nodiscard]] size_type size() const noexcept { return m_vector.size(); }

    [[nodiscard]] size_type capacity() const noexcept { return m_vector.capacity(); }

    [[nodiscard]] bool UsesPreallocatedStorage() const noexcept { return kUsesPreallocatedStorage; }

    T& operator[](size_type index) { return m_vector[index]; }

    const T& operator[](size_type index) const { return m_vector[index]; }

    iterator begin() noexcept { return m_vector.begin(); }

    const_iterator begin() const noexcept { return m_vector.begin(); }

    const_iterator cbegin() const noexcept { return m_vector.cbegin(); }

    iterator end() noexcept { return m_vector.end(); }

    const_iterator end() const noexcept { return m_vector.end(); }

    const_iterator cend() const noexcept { return m_vector.cend(); }

    template <typename U = T>
    [[nodiscard]] std::enable_if_t<!std::is_same_v<U, bool>, std::span<const U>> AsSpan() const noexcept
    {
        return std::span<const U>(m_vector.data(), m_vector.size());
    }

   private:
    static constexpr bool kUsesPreallocatedStorage = MaxPreallocatedElements > 0;

#if defined(_MSC_VER) && defined(_DEBUG)
    // MSVC Debug STL may allocate extra vector bookkeeping (iterator/proxy state)
    // through the same PMR resource. Reserve a small fixed slack in fixed-capacity mode.
    static constexpr std::size_t kInlineBufferDebugOverhead = kUsesPreallocatedStorage ? 256u : 0u;
#else
    static constexpr std::size_t kInlineBufferDebugOverhead = 0u;
#endif

    static constexpr std::size_t kInlineBufferBytes =
        MaxPreallocatedElements == 0 ? 1u : (MaxPreallocatedElements * sizeof(T) + alignof(T) + kInlineBufferDebugOverhead);

    void EnsureCapacityFor(size_type requestedSize)
    {
        // In heap-backed mode, growth is unconstrained and delegated to std::pmr::vector.
        if constexpr (kUsesPreallocatedStorage)
        {
            if (requestedSize > MaxPreallocatedElements)
            {
                THROW_STD_RUNTIME_ERROR("FlexibleVector exceeded preallocated capacity");
            }
        }
    }

    alignas(std::max_align_t) std::array<std::byte, kInlineBufferBytes> m_inlineBuffer;
    std::pmr::monotonic_buffer_resource m_stackResource;
    std::pmr::vector<T> m_vector;
};

#endif
