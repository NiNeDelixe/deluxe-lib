#pragma once

#include "deluxe_lib/core/core.hpp"

#include <unordered_map>
#include <vector>
#include <string>

template<class T>
class DataStruct;

namespace detail {

constexpr std::size_t cstrlen(const char* str) noexcept 
{
    std::size_t len = 0;
    while (str[len]) 
        ++len;
    return len;
}

constexpr std::uint64_t fnv1a_hash(const char* str, std::size_t len) noexcept 
{
    std::uint64_t hash = 14695981039346656037ull;   // FNV offset basis
    for (std::size_t i = 0; i < len; ++i) 
    {
        hash ^= static_cast<std::uint64_t>(static_cast<unsigned char>(str[i]));
        hash *= 1099511628211ull;                    // FNV prime
    }
    return hash;
}

template<class T>
constexpr std::uint64_t generate_type_id() noexcept 
{
#if defined(_MSC_VER)
    return fnv1a_hash(__FUNCSIG__, cstrlen(__FUNCSIG__));
#else
    return fnv1a_hash(__PRETTY_FUNCTION__, cstrlen(__PRETTY_FUNCTION__));
#endif
}

} // namespace detail

template<class TYPE, std::uint64_t type_id = detail::generate_type_id<TYPE>()>
class DataVector
{
private:
    using refs_type = std::vector<std::pair<uint64_t, TYPE*>>;

public:
    DataVector() = default;
    DataVector(const TYPE& value);
    ~DataVector();

public:
    operator TYPE()
    {
        return m_data;
    }

public:
    GETTER_SETTER(refs_type, m_refs, Refs)

private:
    static refs_type m_refs;
    TYPE m_data;

    // template<class T>
    // friend DataStruct<T>;
};

template<class DATA, std::uint64_t type_id>
std::vector<std::pair<std::uint64_t, DATA*>> DataVector<DATA, type_id>::m_refs = {};

template<class TYPE, std::uint64_t type_id> 
inline DataVector<TYPE, type_id>::DataVector(const TYPE &value)
{
    m_data = value;
    m_refs.push_back({type_id, &m_data});
}

template<class TYPE, std::uint64_t type_id> 
inline DataVector<TYPE, type_id>::~DataVector() 
{
    auto it = std::find_if(m_refs.begin(), m_refs.end(),
        [this](auto& p)
        { 
            return p.second == &m_data; 
        }
    );

    if (it != m_refs.end()) 
        m_refs.erase(it);
}
