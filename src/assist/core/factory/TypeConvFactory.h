#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <functional>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>

namespace assist::core {

class TypeConvFactory {
    friend class RegisterObject;
public:
    typedef std::function<void(const void*,void*)> ConvFunc;

    class TypeConvEntry {
    public:
        typedef std::shared_ptr<TypeConvEntry> SPtr;

        TypeConvEntry(const std::type_info & t1, const std::type_info & t2, ConvFunc f)
        : _t1(t1)
        , _t2(t2)
        , _func(f) {}

        bool canCastInput(const std::type_info & t) {
            return core::helper::AbiCast::can_dynamic_cast(t,_t1);
        }

        bool canCastOutput(const std::type_info & t) {
            return core::helper::AbiCast::can_dynamic_cast(t,_t2);
        }

        bool canCastInputOutput(const std::type_info & t1,const std::type_info & t2) {
            return core::helper::AbiCast::can_dynamic_cast(t1,_t1) &&
                   core::helper::AbiCast::can_dynamic_cast(t2,_t2);
        }

        void conv(const std::type_info & real_type_1,const void * _src,
                  const std::type_info & real_type_2,void * _dst) {
            const void * src = core::helper::AbiCast::abi_dynamic_cast(_src,real_type_1,_t1);
            void * dst = core::helper::AbiCast::abi_dynamic_cast(_dst,real_type_2,_t2);
            _func(src,dst);
        }

        inline const std::type_info & getFromType() const {
            return _t1;
        }

        inline const std::type_info & getDstType() const {
            return _t2;
        }

        inline const ConvFunc & getFunc() const {
            return _func;
        }

    private:
        const std::type_info & _t1;
        const std::type_info & _t2;
        ConvFunc _func;
    };

public:

    static inline void getEntries(std::vector<TypeConvEntry::SPtr> & entries,const std::type_info & t1,const std::type_info & t2) {
        entries.clear();
        for (unsigned i=0;i<getInstance()->m_entries.size();i++) {
            if (getInstance()->m_entries[i]->canCastInputOutput(t1,t2)) {
                entries.push_back(getInstance()->m_entries[i]);
            }
        }
    }

    static inline TypeConvEntry::SPtr getEntry(const std::type_info & t1,const std::type_info & t2) {
        for (unsigned i=0;i<getInstance()->m_entries.size();i++) {
            if (getInstance()->m_entries[i]->canCastInputOutput(t1,t2)) {
                return getInstance()->m_entries[i];
            }
        }
        return NULL;
    }


    static inline bool hasInput(const std::type_info & t1) {
        return getInstance()->_canCastInput(t1);
    }

    static inline bool hasOutput(const std::type_info & t1) {
        return getInstance()->_canCastOutput(t1);
    }

    static inline bool hasInputOutput(const std::type_info & t1,const std::type_info & t2) {
        return getInstance()->_hasInputOutput(t1,t2);
    }

    class RegisterConversion {
    public:

        RegisterConversion(const std::string& /*description*/) {}

        template<class T1,class T2>
        inline RegisterConversion& add(std::function<void(const T1*,T2*)> func) {
            getInstance()->resgister_conversion<T1,T2>(func);
            return *this;
        }

        operator int() { return 0; }

    };

    static TypeConvFactory * getInstance();

    inline const std::vector<TypeConvEntry::SPtr> & getEntries() { return m_entries; }

private:
    template<class T1,class T2>
    inline void resgister_conversion(std::function<void(const T1*,T2*)> func) {
        TypeConvEntry::SPtr entry(new TypeConvEntry(typeid(T1),
                                                    typeid(T2),
                                                    *((ConvFunc*) &func)));

        m_entries.push_back(entry);
    }

    inline bool _canCastInput(const std::type_info & t1) {
        for (unsigned i=0;i<m_entries.size();i++) {
            TypeConvEntry::SPtr conv = m_entries[i];

            if (conv->canCastInput(t1))
                return true;
        }

        return false;
    }

    inline bool _canCastOutput(const std::type_info & t1) {
        for (unsigned i=0;i<m_entries.size();i++) {
            TypeConvEntry::SPtr conv = m_entries[i];

            if (conv->canCastOutput(t1))
                return true;
        }

        return false;
    }

    inline bool _hasInputOutput(const std::type_info & t1,const std::type_info & t2) {
        for (unsigned i=0;i<m_entries.size();i++) {
            TypeConvEntry::SPtr conv = m_entries[i];

            if (conv->canCastInputOutput(t1,t2))
                return true;
        }

        return false;
    }

private:
    std::vector<TypeConvEntry::SPtr> m_entries;

    TypeConvFactory() {}

};



}
