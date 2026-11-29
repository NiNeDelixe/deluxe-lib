#ifndef SERIALIZATION_CODEC_HPP
#define SERIALIZATION_CODEC_HPP

#include "deluxe_lib/core/core.hpp"

#include <cstdint>
#include <functional>
#include <istream>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <vector>
#include <filesystem>

#include "deluxe_lib/serialization/Syntax.hpp"

namespace serialization_detail 
{

struct FieldBase
{
    virtual ~FieldBase() = default;
    virtual const char* name() const noexcept = 0;
};

} // namespace serialization_detail

template<class OBJECT>
class Codec
{
public:
    class Field : public serialization_detail::FieldBase
    {
    public:
        virtual void write(const OBJECT& obj, nlohmann::json& j) const = 0;
        virtual bool read (OBJECT& obj, const nlohmann::json& j) const = 0;
        virtual bool applyDefault(OBJECT& obj) const = 0;
    };

private:
    template<class Derived, class T>
    struct Primitive : Field
    {
        using MemberPtr = T OBJECT::*;

        Derived& fieldOf(const char* name)
        { 
            m_name = name; 
            return self(); 
        }

        Derived& optionalFieldOf(const char* name, const T& def)
        { 
            m_name = name; 
            m_optional = true; 
            m_default = def; 
            return self(); 
        }

        Derived& forGetter(MemberPtr p)
        { 
            m_member = p; 
            return self(); 
        }

        const char* name() const noexcept override
        { 
            return m_name ? m_name : ""; 
        }

        void write(const OBJECT& obj, nlohmann::json& j) const override
        {
            if (!m_member || !m_name)
            { 
                return;
            }

            j[m_name] = toJson(obj.*m_member);
        }

        bool read(OBJECT& obj, const nlohmann::json& j) const override
        {
            if (!m_member || !m_name) 
            {
                return false;
            }

            auto it = j.find(m_name);

            if (it == j.end()) 
            {
                return false;
            }

            T out{};

            if (!fromJson(*it, out)) 
            {
                return false;
            }

            obj.*m_member = std::move(out);
            return true;
        }

        bool applyDefault(OBJECT& obj) const override
        {
            if (!m_member)
            {
                return true;
            }

            if (!m_optional) 
            {
                return false;
            }

            obj.*m_member = m_default;
            return true;
        }
        
    private:
        Derived& self() noexcept { return static_cast<Derived&>(*this); }

        static nlohmann::json toJson(const T& v)
        {
            if constexpr (std::is_same_v<T, char>)
            {
                return nlohmann::json(static_cast<int>(v));
            }
            else
            {
                return nlohmann::json(v);
            }
        }

        static bool fromJson(const nlohmann::json& json, T& out)
        {
            if constexpr (std::is_same_v<T, char>) 
            {
                if (!json.is_number_integer()) 
                {
                    return false;
                }
                out = static_cast<char>(json.get<int>());

                return true;
            } 
            else if constexpr (std::is_same_v<T, bool>) 
            {
                if (json.is_boolean()) 
                { 
                    out = json.get<bool>(); 
                    return true; 
                }
                if (json.is_number_integer()) 
                { 
                    out = (json.get<long long>() != 0); 
                    return true; 
                }
                return false;
            } 
            else if constexpr (std::is_integral_v<T>) 
            {
                if (!json.is_number_integer() && !json.is_number_unsigned()) 
                {
                    return false;
                }
                try 
                { 
                    out = json.get<T>(); 
                    return true; 
                }
                catch (...) 
                { 
                    return false; 
                }
            } 
            else if constexpr (std::is_floating_point_v<T>) 
            {
                if (!json.is_number()) 
                {
                    return false;
                }
                try
                { 
                    out = json.get<T>(); 
                    return true; 
                }
                catch (...) 
                { 
                    return false; 
                }
            } 
            else if constexpr (std::is_same_v<T, std::string>) 
            {
                if (!json.is_string()) 
                {
                    return false;
                }
                out = json.get<std::string>();
                return true;
            } 
            else 
            {
                try 
                { 
                    json.get_to(out); return true; 
                }
                catch (...) 
                { 
                    return false; 
                }
            }
        }

    private:
        const char* m_name = nullptr;
        MemberPtr m_member = nullptr;
        T m_default = {};
        bool m_optional = false;
    };

public:
    struct BOOL : Primitive<BOOL, bool> {};
    struct BYTE : Primitive<BYTE, char> {};
    struct SHORT : Primitive<SHORT, int16_t> {};
    struct INT : Primitive<INT, int32_t> {};
    struct LONG : Primitive<LONG, int64_t> {};
    struct FLOAT : Primitive<FLOAT, float> {};
    struct DOUBLE : Primitive<DOUBLE, double> {};
    struct STRING : Primitive<STRING, std::string> {};
    struct PATH : Primitive<PATH, std::filesystem::path> {};

public:
    Codec() = default;
    ~Codec() = default;

    void setFormat(std::shared_ptr<serialization::Format> f)
    { 
        if (f) m_format = std::move(f); 
    }

    const std::shared_ptr<serialization::Format>& format() const noexcept
    { 
        return m_format; 
    }

    void addField(std::shared_ptr<Field> field) 
    { 
        m_fields.push_back(std::move(field)); 
    }
    void setFactory(std::function<std::unique_ptr<OBJECT>()> f) 
    { 
        m_factory = std::move(f); 
    }

    void serialize(const OBJECT& obj, std::ostream& os) const
    {
        nlohmann::json j = nlohmann::json::object();
        for (auto& f : m_fields) 
        {
            f->write(obj, j);
        }
        m_format->write(j, os);
    }

    bool deserialize(OBJECT& obj, std::istream& is) const
    {
        nlohmann::json j;

        if (!m_format->read(is, j)) 
        {
            return false;
        }
        if (!j.is_object())     
        {    
            return false;
        }

        std::vector<bool> seen(m_fields.size(), false);
        for (std::size_t i = 0; i < m_fields.size(); ++i) 
        {
            if (j.contains(m_fields[i]->name())) 
            {
                if (!m_fields[i]->read(obj, j))
                { 
                    return false;
                }
                seen[i] = true;
            }
        }
        for (std::size_t i = 0; i < m_fields.size(); ++i) 
        {
            if (!seen[i] && !m_fields[i]->applyDefault(obj)) 
            {
                return false;
            }
        }
        return true;
    }

    std::unique_ptr<OBJECT> deserializeNew(std::istream& is) const
    {
        std::unique_ptr<OBJECT> obj;
        if (m_factory) 
        {
            obj = m_factory();
        }

        if constexpr (std::is_default_constructible_v<OBJECT>) 
        {
            if (!obj) 
            {
                obj = std::make_unique<OBJECT>();
            }
        }

        if (!obj) 
        {
            return nullptr;
        }

        if (!deserialize(*obj, is)) 
        {
            return nullptr;
        }

        return obj;
    }

private:
    std::vector<std::shared_ptr<Field>> m_fields;
    std::function<std::unique_ptr<OBJECT>()> m_factory;
    std::shared_ptr<serialization::Format> m_format = std::make_shared<serialization::JsonFormat>(/*indent=*/2);
};

#endif // SERIALIZATION_CODEC_HPP
