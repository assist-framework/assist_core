#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <functional>
#include <memory>
#include <typeindex>

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>

namespace assist::core {

class TypeConvFactory {
    friend class RegisterObject;

public:
    typedef void (*ConvFunc)(const void*, void*);

    class TypeConvEntry {
        friend class TypeConvFactory;

    public:
        typedef std::shared_ptr<TypeConvEntry> SPtr;

        TypeConvEntry(const std::type_info& t1,
                      const std::type_info& t2,
                      ConvFunc f)
            : _t1(t1)
            , _t2(t2)
            , _t1_index(t1)
            , _t2_index(t2)
            , _func(f)
        {}

        bool canCastInput(const std::type_info& real_type, const void* src) const {
            // fast path exact match
            if (_t1_index == std::type_index(real_type))
                return true;

            return core::helper::AbiCast::abi_dynamic_cast(
                       const_cast<void*>(src), real_type, _t1) != nullptr;
        }

        bool canCastOutput(const std::type_info& real_type, void* dst) const {
            if (_t2_index == std::type_index(real_type))
                return true;

            return core::helper::AbiCast::abi_dynamic_cast(
                       dst, real_type, _t2) != nullptr;
        }

        bool canCastInputOutput(const std::type_info& t1, const void* src,
                                const std::type_info& t2, void* dst) const {
            return canCastInput(t1, src) && canCastOutput(t2, dst);
        }

        inline void conv(const void* _src,void* _dst) const { _func(_src, _dst); }

        inline const std::type_info& getFromType() const { return _t1; }
        inline const std::type_info& getDstType() const { return _t2; }
        inline ConvFunc getFunc() const { return _func; }

    private:
        const std::type_info& _t1;
        const std::type_info& _t2;

        std::type_index _t1_index;
        std::type_index _t2_index;

        ConvFunc _func;
    };

public:

    static inline TypeConvEntry::SPtr getEntry(const std::type_info& t1, const void* src,const std::type_info& t2, void* dst) {
        // Prefer the registered exact conversion before probing inheritance.
        // Data types such as std::vector are non-polymorphic classes: asking
        // __dynamic_cast about an unrelated earlier entry is undefined and can
        // crash even though an exact conversion is registered later.
        const std::type_index input_type(t1);
        const std::type_index output_type(t2);
        for (const auto& e : getInstance()->m_entries) {
            if (e->_t1_index == input_type && e->_t2_index == output_type) {
                return e;
            }
        }

        for (const auto& e : getInstance()->m_entries) {
            if (e->canCastInputOutput(t1, src, t2, dst)) {
                return e;
            }
        }
        return nullptr;
    }

    static inline bool hasInput(const std::type_info& t1) {
        return getInstance()->_hasExactInput(t1);
    }

    static inline bool hasOutput(const std::type_info& t1) {
        return getInstance()->_hasExactOutput(t1);
    }

    class RegisterConversion {
    public:
        RegisterConversion(const std::string&) {}

        template<class T1, class T2>
        inline RegisterConversion& add(void (*func)(const T1*, T2*)) {
            getInstance()->resgister_conversion<T1, T2>(func);
            return *this;
        }

        operator int() { return 0; }
    };

    static TypeConvFactory* getInstance();

    inline const std::vector<TypeConvEntry::SPtr>& getEntries() {
        return m_entries;
    }

private:

    template<class T1, class T2>
    inline void resgister_conversion(void (*func)(const T1*, T2*)) {
        m_entries.emplace_back(
            std::make_shared<TypeConvEntry>(
                typeid(T1),
                typeid(T2),
                (ConvFunc)func
            )
        );
    }

    inline bool _hasExactInput(const std::type_info& t1) {
        std::type_index ti(t1);
        for (const auto& e : m_entries) {
            if (e->_t1_index == ti)
                return true;
        }
        return false;
    }

    inline bool _hasExactOutput(const std::type_info& t1) {
        std::type_index ti(t1);
        for (const auto& e : m_entries) {
            if (e->_t2_index == ti)
                return true;
        }
        return false;
    }

private:
    std::vector<TypeConvEntry::SPtr> m_entries;

    TypeConvFactory() {}
};

}
