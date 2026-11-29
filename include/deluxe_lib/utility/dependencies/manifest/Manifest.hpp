#ifndef MANIFEST_MANIFEST_HPP
#define MANIFEST_MANIFEST_HPP

#include "deluxe_lib/core/core.hpp"

#include <filesystem>
#include <string>

#include "deluxe_lib/utility/logger/LoggerProvider.hpp"
#include "deluxe_lib/serialization/SerializableObject.hpp"

class Manifest : public SerializableObject<Manifest>
{
    DL_DELETE_COPY(Manifest)
    DL_PRIVATE_CONSTRUCTOR(Manifest)

public:
    Manifest(const std::string& name, const std::filesystem::path& path)
        : m_manifest_names(name), m_manifest_path(path)
    {

    }

public:
    ~Manifest() = default;

public:
    /// @brief read new or new manifest
    /// @param path path to manifest folder
    /// @param manifest_name name of manifest file
    /// @return manifest
    static Manifest readOrNewManifest(const std::filesystem::path& path = ".", const std::string& manifest_name = "manifest.json");

public:
    Codec<Manifest> codec() override;

private:
    std::string m_manifest_names = "manifest.json";
    std::filesystem::path m_manifest_path = ".";
};

#endif // MANIFEST_MANIFEST_HPP
