#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <tuple>
#include <utility>

#include "deluxe_lib/math/simd/DataBlock.hpp"

struct Plain { int a, b; };              // без SoaLayout → AoS
struct Vec3  { float x, y, z; };         // с SoaLayout   → SoA

template<>
struct SoaLayout<Vec3>
{
    static constexpr std::size_t field_count = 3;
    template<std::size_t I> using field = float;

    template<std::size_t I>
    static float& get(Vec3& v)
    {
        if constexpr (I == 0) return v.x;
        else if constexpr (I == 1) return v.y;
        else                  return v.z;
    }
    template<std::size_t I>
    static const float& get(const Vec3& v)
    {
        if constexpr (I == 0) return v.x;
        else if constexpr (I == 1) return v.y;
        else                  return v.z;
    }
};

TEST_CASE("has_soa_v правильно классифицирует типы", "[datablock][compile]")
{
    STATIC_REQUIRE_FALSE(has_soa_v<int>);
    STATIC_REQUIRE_FALSE(has_soa_v<float>);
    STATIC_REQUIRE_FALSE(has_soa_v<Plain>);
    STATIC_REQUIRE(has_soa_v<Vec3>);
    STATIC_REQUIRE(has_soa_v<std::tuple<float, int>>);
    STATIC_REQUIRE_FALSE(has_soa_v<std::tuple<>>);
    STATIC_REQUIRE(SoaLayout<Vec3>::field_count == 3);
}

TEST_CASE("AoS: пустой блок", "[datablock][aos]")
{
    DataBlock<Plain> b;
    REQUIRE(b.size() == 0);
    REQUIRE(b.empty());
}

TEST_CASE("AoS: push_back и operator[]", "[datablock][aos]")
{
    DataBlock<Plain> b;
    b.push_back({1, 2});
    b.push_back({3, 4});

    REQUIRE(b.size() == 2);
    REQUIRE_FALSE(b.empty());
    REQUIRE(b[0].a == 1);
    REQUIRE(b[0].b == 2);
    REQUIRE(b[1].a == 3);
    REQUIRE(b[1].b == 4);
}

TEST_CASE("AoS: get/set", "[datablock][aos]")
{
    DataBlock<Plain> b;
    b.push_back({1, 2});

    auto v = b.get(0);
    REQUIRE(v.a == 1);
    REQUIRE(v.b == 2);

    b.set(0, {9, 8});
    REQUIRE(b[0].a == 9);
    REQUIRE(b[0].b == 8);
}

TEST_CASE("AoS: reserve / clear / повторное использование", "[datablock][aos]")
{
    DataBlock<Plain> b;
    b.reserve(100);
    REQUIRE(b.size() == 0);

    b.push_back({1, 2});
    REQUIRE(b.size() == 1);

    b.clear();
    REQUIRE(b.size() == 0);
    REQUIRE(b.empty());

    b.push_back({5, 6});
    REQUIRE(b.size() == 1);
    REQUIRE(b[0].a == 5);
    REQUIRE(b[0].b == 6);
}

TEST_CASE("AoS: выравнивание data()", "[datablock][aos][alignment]")
{
    DataBlock<Plain> b64;
    b64.push_back({1, 2});
    REQUIRE(reinterpret_cast<std::uintptr_t>(b64.data()) % 64 == 0);

    DataBlock<Plain, 32> b32;
    b32.push_back({1, 2});
    REQUIRE(reinterpret_cast<std::uintptr_t>(b32.data()) % 32 == 0);

    DataBlock<Plain, 128> b128;
    b128.push_back({1, 2});
    REQUIRE(reinterpret_cast<std::uintptr_t>(b128.data()) % 128 == 0);
}

TEST_CASE("AoS: выравнивание сохраняется после многих push_back",
          "[datablock][aos][alignment]")
{
    DataBlock<Plain, 64> b;
    for (int i = 0; i < 1000; ++i)
        b.push_back({i, -i});

    REQUIRE(b.size() == 1000);
    REQUIRE(reinterpret_cast<std::uintptr_t>(b.data()) % 64 == 0);

    for (int i = 0; i < 1000; ++i) {
        REQUIRE(b[i].a ==  i);
        REQUIRE(b[i].b == -i);
    }
}

// ===========================================================================
// SoA-режим
// ===========================================================================

TEST_CASE("SoA: пустой блок", "[datablock][soa]")
{
    DataBlock<Vec3> b;
    REQUIRE(b.size() == 0);
    REQUIRE(b.empty());
    REQUIRE(b.field<0>().empty());
    REQUIRE(b.field<1>().empty());
    REQUIRE(b.field<2>().empty());
}

TEST_CASE("SoA: push_back раскладывает значения по полям",
          "[datablock][soa]")
{
    DataBlock<Vec3> b;
    b.push_back({1.0f, 2.0f, 3.0f});
    b.push_back({4.0f, 5.0f, 6.0f});

    REQUIRE(b.size() == 2);
    REQUIRE(b.field<0>().size() == 2);
    REQUIRE(b.field<1>().size() == 2);
    REQUIRE(b.field<2>().size() == 2);

    REQUIRE(b.field<0>()[0] == 1.0f);
    REQUIRE(b.field<0>()[1] == 4.0f);
    REQUIRE(b.field<1>()[0] == 2.0f);
    REQUIRE(b.field<1>()[1] == 5.0f);
    REQUIRE(b.field<2>()[0] == 3.0f);
    REQUIRE(b.field<2>()[1] == 6.0f);
}

TEST_CASE("SoA: поля остаются согласованными", "[datablock][soa]")
{
    DataBlock<Vec3> b;
    for (int i = 0; i < 100; ++i)
        b.push_back({float(i), float(i) * 2, float(i) * 3});

    REQUIRE(b.size() == 100);
    REQUIRE(b.field<0>().size() == 100);
    REQUIRE(b.field<1>().size() == 100);
    REQUIRE(b.field<2>().size() == 100);

    for (int i = 0; i < 100; ++i) {
        REQUIRE(b.field<0>()[i] == float(i));
        REQUIRE(b.field<1>()[i] == float(i) * 2);
        REQUIRE(b.field<2>()[i] == float(i) * 3);
    }
}

TEST_CASE("SoA: get/set round-trip", "[datablock][soa]")
{
    DataBlock<Vec3> b;
    b.push_back({1.0f, 2.0f, 3.0f});

    Vec3 v = b.get(0);
    REQUIRE(v.x == 1.0f);
    REQUIRE(v.y == 2.0f);
    REQUIRE(v.z == 3.0f);

    b.set(0, {7.0f, 8.0f, 9.0f});
    v = b.get(0);
    REQUIRE(v.x == 7.0f);
    REQUIRE(v.y == 8.0f);
    REQUIRE(v.z == 9.0f);

    // поля обновились синхронно
    REQUIRE(b.field<0>()[0] == 7.0f);
    REQUIRE(b.field<1>()[0] == 8.0f);
    REQUIRE(b.field<2>()[0] == 9.0f);
}

TEST_CASE("SoA: изменение через field<I>() отражается в get()",
          "[datablock][soa]")
{
    DataBlock<Vec3> b;
    b.push_back({1, 2, 3});

    b.field<0>()[0] = 100.0f;

    auto v = b.get(0);
    REQUIRE(v.x == 100.0f);
    REQUIRE(v.y ==   2.0f);
    REQUIRE(v.z ==   3.0f);
}

TEST_CASE("SoA: выравнивание field_data<I>()", "[datablock][soa][alignment]")
{
    DataBlock<Vec3> b;
    b.push_back({1, 2, 3});

    REQUIRE(reinterpret_cast<std::uintptr_t>(b.field_data<0>()) % 64 == 0);
    REQUIRE(reinterpret_cast<std::uintptr_t>(b.field_data<1>()) % 64 == 0);
    REQUIRE(reinterpret_cast<std::uintptr_t>(b.field_data<2>()) % 64 == 0);
}

TEST_CASE("SoA: нестандартное выравнивание", "[datablock][soa][alignment]")
{
    DataBlock<Vec3, 32> b32;
    b32.push_back({1, 2, 3});
    REQUIRE(reinterpret_cast<std::uintptr_t>(b32.field_data<0>()) % 32 == 0);

    DataBlock<Vec3, 128> b128;
    b128.push_back({1, 2, 3});
    REQUIRE(reinterpret_cast<std::uintptr_t>(b128.field_data<0>()) % 128 == 0);
}

TEST_CASE("SoA: reserve резервирует все поля", "[datablock][soa]")
{
    DataBlock<Vec3> b;
    b.reserve(1000);
    REQUIRE(b.size() == 0);
    REQUIRE(b.field<0>().capacity() >= 1000);
    REQUIRE(b.field<1>().capacity() >= 1000);
    REQUIRE(b.field<2>().capacity() >= 1000);
}

TEST_CASE("SoA: clear очищает все поля", "[datablock][soa]")
{
    DataBlock<Vec3> b;
    b.push_back({1, 2, 3});
    b.push_back({4, 5, 6});
    REQUIRE(b.size() == 2);

    b.clear();
    REQUIRE(b.size() == 0);
    REQUIRE(b.field<0>().empty());
    REQUIRE(b.field<1>().empty());
    REQUIRE(b.field<2>().empty());

    // можно снова наполнять
    b.push_back({10, 20, 30});
    REQUIRE(b.size() == 1);
    REQUIRE(b.field<0>()[0] == 10.0f);
    REQUIRE(b.field<1>()[0] == 20.0f);
    REQUIRE(b.field<2>()[0] == 30.0f);
}

// ===========================================================================
// std::tuple — автоматическая SoA
// ===========================================================================

TEST_CASE("tuple: автоматическая SoA-раскладка", "[datablock][soa][tuple]")
{
    DataBlock<std::tuple<float, int>> b;
    b.push_back({1.5f, 10});
    b.push_back({2.5f, 20});

    REQUIRE(b.size() == 2);
    REQUIRE(b.field<0>().size() == 2);
    REQUIRE(b.field<1>().size() == 2);

    REQUIRE(b.field<0>()[0] == 1.5f);
    REQUIRE(b.field<0>()[1] == 2.5f);
    REQUIRE(b.field<1>()[0] == 10);
    REQUIRE(b.field<1>()[1] == 20);

    auto t0 = b.get(0);
    REQUIRE(std::get<0>(t0) == 1.5f);
    REQUIRE(std::get<1>(t0) == 10);

    b.set(1, {9.0f, 99});
    REQUIRE(b.field<0>()[1] ==  9.0f);
    REQUIRE(b.field<1>()[1] == 99);
}

TEST_CASE("tuple: выравнивание полей", "[datablock][soa][tuple][alignment]")
{
    DataBlock<std::tuple<float, int>> b;
    b.push_back({1.0f, 1});
    REQUIRE(reinterpret_cast<std::uintptr_t>(b.field_data<0>()) % 64 == 0);
    REQUIRE(reinterpret_cast<std::uintptr_t>(b.field_data<1>()) % 64 == 0);
}

TEST_CASE("tuple<>: пустой tuple", "[datablock][soa][tuple]")
{
    DataBlock<std::tuple<>> b;
    // не проверяем size() — реализация через std::get<0> на пустом tuple
    // невалидна; в текущей реализации field_count == 0 → падает внутрь
    // AoS-ветки? Нет, has_soa_v<std::tuple<>> == true, но tuple пустой.
    // Это граничный случай — просто убеждаемся, что не падает при создании.
    REQUIRE(b.size() == 0);
}
