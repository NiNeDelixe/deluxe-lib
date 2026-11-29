#ifndef SERIALIZATION_SERIALIZER_HPP
#define SERIALIZATION_SERIALIZER_HPP

#include <any>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "deluxe_lib/core/core.hpp"
#include "deluxe_lib/serialization/Codec.hpp"
#include "deluxe_lib/serialization/Syntax.hpp"

class Serializer
{
public:
    class Instance
    {
    public:
        using FieldsType = std::vector<std::shared_ptr<serialization_detail::FieldBase>>;

        template<class T, class... Args>
        using FactoryPtr = std::unique_ptr<T>(*)(Args...);

        Instance() = default;
        ~Instance() = default;

        template<class... CODECS>
        Instance& group(CODECS&&... codecs)
        {
            (addField(std::forward<CODECS>(codecs)), ...);
            return *this;
        }

        template<class T, class... Args>
        Instance& apply(FactoryPtr<T, Args...> constructor)
        {
            static_assert((std::is_default_constructible_v<Args> && ...),
                "Serializer::Instance::apply requires default-constructible args");

            m_factory = std::function<std::unique_ptr<T>()>(
                [constructor]() 
                    { 
                        return constructor(Args{}...); 
                    }
                );
            return *this;
        }

        Instance& withFormat(std::shared_ptr<serialization::Format> f)
        { 
            m_format = std::move(f); return *this; 
        }

        const FieldsType& fields() const noexcept { return m_fields; }

        const std::any& factory() const noexcept { return m_factory; }

        const std::shared_ptr<serialization::Format>& format() const noexcept
        { 
            return m_format; 
        }

    private:
        template<class F>
        void addField(F&& field)
        {
            using Decayed = std::decay_t<F>;
            m_fields.push_back(std::make_shared<Decayed>(std::forward<F>(field)));
        }

        FieldsType m_fields;
        std::any m_factory;
        std::shared_ptr<serialization::Format> m_format;
    };

public:
    Serializer() = default;
    ~Serializer() = default;

    template<class T>
    static Codec<T> createCodec(std::function<void(Instance&)> func, std::shared_ptr<serialization::Format> format = nullptr);
};

template<class T>
inline Codec<T> Serializer::createCodec(std::function<void(Instance&)> func, std::shared_ptr<serialization::Format> format)
{
    Instance inst;
    func(inst);

    Codec<T> codec;

    if (format)
    {          
        codec.setFormat(std::move(format));
    }
    else if (inst.format())  
    {
        codec.setFormat(inst.format());
    }

    for (auto& fb : inst.fields()) 
    {
        if (auto f = std::dynamic_pointer_cast<typename Codec<T>::Field>(fb))
        {
            codec.addField(std::move(f));
        }
    }

    if (inst.factory().has_value()) 
    {
        if (auto* f = std::any_cast<std::function<std::unique_ptr<T>()>>(&inst.factory()))
        {
            codec.setFactory(*f);
        }
    }
    return codec;
}

#endif // SERIALIZATION_SERIALIZER_HPP