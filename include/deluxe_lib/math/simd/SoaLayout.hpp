#ifndef SIMD_SOA_LAYOUT_HPP_
#define SIMD_SOA_LAYOUT_HPP_

#include <tuple>
#include <type_traits>

#include "deluxe_lib/math/simd/AlignedAllocator.hpp"

template<class T>
struct SoaLayout
{
    static constexpr std::size_t field_count = 0;
};

template<class T>
inline constexpr bool has_soa_v = (SoaLayout<T>::field_count > 0);

template<class... Ts>
struct SoaLayout<std::tuple<Ts...>>
{
    static constexpr std::size_t field_count = sizeof...(Ts);

    template<std::size_t I>
    using field = std::tuple_element_t<I, std::tuple<Ts...>>;

    template<std::size_t I>
    static auto& get(std::tuple<Ts...>& t) { return std::get<I>(t); }

    template<std::size_t I>
    static const auto& get(const std::tuple<Ts...>& t) { return std::get<I>(t); }
};

namespace detail {

template<class T, std::size_t Align, std::size_t... Is>
static auto make_soa_storage(std::index_sequence<Is...>)
    -> std::tuple<AlignedVec<typename SoaLayout<T>::template field<Is>, Align>...>;

template<class T, std::size_t Align>
using SoaStorageT = decltype(detail::make_soa_storage<T, Align>(
    std::make_index_sequence<SoaLayout<T>::field_count>{}));

template<class T, std::size_t Align, bool HasSoa = has_soa_v<T>>
struct StorageSelector
{
    using type = AlignedVec<T, Align>;              // AoS
};

template<class T, std::size_t Align>
struct StorageSelector<T, Align, true>
{
    using type = SoaStorageT<T, Align>;             // SoA
};

template<class T, std::size_t Align>
using StorageT = typename StorageSelector<T, Align>::type;

} // namespace detail

#endif // SIMD_SOA_LAYOUT_HPP_
