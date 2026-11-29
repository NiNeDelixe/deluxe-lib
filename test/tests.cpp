#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <istream>
#include <ostream>

// #include <deluxe_lib/sample_library.hpp>

#include "deluxe_lib/math/vectorization/DataStruct.hpp"
#include "deluxe_lib/math/vectorization/DataVector.hpp"

#include "deluxe_lib/configs/settings/Settings.hpp"

#include "deluxe_lib/serialization/Serializer.hpp"

struct test2
{
    test2(int a, int b) : a(a), b(b) {}
    test2() {}
    int a = 0;
    bool b = false;
};

TEST_CASE("Codec", "[serialization]")
{
    Codec<test2> RECORD_CODEC = Serializer::createCodec<test2>(
        [=](Serializer::Instance& instance)
        {
            instance.group(
                Codec<test2>::INT().fieldOf("a").forGetter(&test2::a),
                Codec<test2>::BOOL().fieldOf("b").forGetter(&test2::b)
            ).apply(+[](int a, bool b) { return std::make_unique<test2>(a, b); });
        },
        std::make_shared<serialization::JsonFormat>(2)
    );
    test2 obj(2, true);
    test2 obj1;

    std::ofstream file("test2.json");
    RECORD_CODEC.serialize(obj, file);

    std::ifstream file2("test2.json");
    RECORD_CODEC.deserialize(obj1, file2);
}

#include "deluxe_lib/utility/dependencies/manifest/Manifest.hpp"

TEST_CASE("Manifest", "[dependencies]")
{
    Manifest man = Manifest::readOrNewManifest();

    man.codec().serialize(man, std::cout);
}