#include "deluxe_lib/utility/dependencies/manifest/Manifest.hpp"

Manifest Manifest::readOrNewManifest(const std::filesystem::path &path, const std::string &manifest_name)
{ 
    LoggerProvider::log(LogLevel::Info, "manifest is not implemented");

    

    return Manifest(manifest_name, path); 
}

Codec<Manifest> Manifest::codec() 
{ 
    return Serializer::createCodec<Manifest>(
        [=](Serializer::Instance& instance)
        {
            instance.group(
                Codec<Manifest>::STRING().fieldOf("manifest_name").forGetter(&Manifest::m_manifest_names),
                Codec<Manifest>::PATH().fieldOf("manifest_path").forGetter(&Manifest::m_manifest_path)
            ).apply(+[](std::string name, std::filesystem::path path) { return std::make_unique<Manifest>(name, path); });
        },
        std::make_shared<serialization::JsonFormat>(2)
    );
}
