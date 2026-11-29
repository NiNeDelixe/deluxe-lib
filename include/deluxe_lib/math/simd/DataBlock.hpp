#ifndef SIMD_DATA_BLOCK_HPP_
#define SIMD_DATA_BLOCK_HPP_

#include <cstddef>
#include <cstdint>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "deluxe_lib/math/simd/AlignedAllocator.hpp"
#include "deluxe_lib/math/simd/SoaLayout.hpp"

template<class T, std::size_t Align = 64>
class DataBlock
{
    static constexpr bool kSoa = has_soa_v<T>;
    static constexpr std::size_t kFieldCount = SoaLayout<T>::field_count;

    using AosStorage = AlignedVec<T, Align>;
    using SoaStorage = detail::StorageT<T, Align>;
    using Storage = std::conditional_t<kSoa, SoaStorage, AosStorage>;

public:
    DataBlock() = default;
    explicit DataBlock(std::size_t n) { reserve(n); }

    std::size_t size() const noexcept
    {
        if constexpr (kSoa) 
            return std::get<0>(m_storage).size();
        else 
            return m_storage.size();
    }
    bool empty() const noexcept { return size() == 0; }

    void reserve(std::size_t n)
    {
        if constexpr (kSoa) 
            reserve_soa(n, std::make_index_sequence<kFieldCount>{});
        else 
            m_storage.reserve(n);
    }

    void clear() noexcept
    {
        if constexpr (kSoa) 
            clear_soa(std::make_index_sequence<kFieldCount>{});
        else 
            m_storage.clear();
    }

    void push_back(const T& v)
    {
        if constexpr (kSoa) 
            push_soa(v, std::make_index_sequence<kFieldCount>{});
        else 
            m_storage.push_back(v);
    }

    template<std::size_t I>
    auto& field() noexcept
    {
        static_assert(kSoa, "field<I>() требует SoaLayout<T>");
        static_assert(I < kFieldCount, "индекс поля вне диапазона");
        return std::get<I>(m_storage);
    }

    template<std::size_t I>
    const auto& field() const noexcept
    {
        static_assert(kSoa, "field<I>() требует SoaLayout<T>");
        static_assert(I < kFieldCount, "индекс поля вне диапазона");
        return std::get<I>(m_storage);
    }

    template<std::size_t I>
    auto* field_data() noexcept
    {
        static_assert(kSoa, "field_data<I>() требует SoaLayout<T>");
        return field<I>().data();
    }

    template<std::size_t I>
    const auto* field_data() const noexcept
    {
        static_assert(kSoa, "field_data<I>() требует SoaLayout<T>");
        return field<I>().data();
    }

    T& operator[](std::size_t i) noexcept
    {
        static_assert(!kSoa, "operator[] недоступен в SoA-режиме — используйте field<I>()");
        return m_storage[i];
    }
    const T& operator[](std::size_t i) const noexcept
    {
        static_assert(!kSoa, "operator[] недоступен в SoA-режиме — используйте field<I>()");
        return m_storage[i];
    }

    T* data() noexcept
    {
        static_assert(!kSoa, "data() недоступен в SoA-режиме — используйте field_data<I>()");
        return m_storage.data();
    }

    const T* data() const noexcept
    {
        static_assert(!kSoa, "data() недоступен в SoA-режиме — используйте field_data<I>()");
        return m_storage.data();
    }

    T get(std::size_t i) const
    {
        if constexpr (kSoa) 
            return get_soa(i, std::make_index_sequence<kFieldCount>{});
        else 
            return m_storage[i];
    }
    void set(std::size_t i, const T& v)
    {
        if constexpr (kSoa) 
            set_soa(i, v, std::make_index_sequence<kFieldCount>{});
        else 
            m_storage[i] = v;
    }

private:
    template<std::size_t... Is>
    void reserve_soa(std::size_t n, std::index_sequence<Is...>)
    {
        (std::get<Is>(m_storage).reserve(n), ...);
    }
    template<std::size_t... Is>
    void push_soa(const T& v, std::index_sequence<Is...>)
    {
        (std::get<Is>(m_storage).push_back(SoaLayout<T>::template get<Is>(v)), ...);
    }
    template<std::size_t... Is>
    void clear_soa(std::index_sequence<Is...>) noexcept
    {
        (std::get<Is>(m_storage).clear(), ...);
    }
    template<std::size_t... Is>
    T get_soa(std::size_t i, std::index_sequence<Is...>) const
    {
        return T{ std::get<Is>(m_storage)[i]... };
    }
    template<std::size_t... Is>
    void set_soa(std::size_t i, const T& v, std::index_sequence<Is...>)
    {
        ((std::get<Is>(m_storage)[i] = SoaLayout<T>::template get<Is>(v)), ...);
    }

    Storage m_storage;
};

#endif // SIMD_DATA_BLOCK_HPP_
