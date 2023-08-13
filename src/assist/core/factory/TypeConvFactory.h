#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/helper/Cast.h>

namespace assist::core {

class TypeConvFactory {
    friend class RegisterObject;
public:
    typedef std::function<void(const void*,void*)> ConvFunc;

    class TypeConvEntry {
    public:
        typedef std::shared_ptr<TypeConvEntry> SPtr;

        TypeConvEntry(helper::CanCast::UPtr t1, helper::CanCast::UPtr t2, ConvFunc f)
        : _t1(std::move(t1))
        , _t2(std::move(t2))
        , _func(f) {}

        bool canCastInput(const std::type_info & t) {
            return _t1->canCast(t);
        }

        bool canCastOutput(const std::type_info & t) {
            return _t2->canCast(t);
        }

        bool canCastInputOutput(const std::type_info & t1,const std::type_info & t2) {
            return _t1->canCast(t1) && _t2->canCast(t2);
        }

        void conv(const std::type_info & real_type_1,const void * d1,
                  const std::type_info & real_type_2,void * d2) {

            void * src = (void*) d1;
            void * dst = (void*) d2;

            _t1->doCast(real_type_1,(void**) &src,(void*) d1);
            _t2->doCast(real_type_2,(void**) &dst,(void*) d2);

            _func(d1,d2);
        }

    private:
        helper::CanCast::UPtr _t1;
        helper::CanCast::UPtr _t2;
        ConvFunc _func;
    };

public:
    typedef std::map<size_t, TypeConvEntry> FromT1ToT2;
    typedef std::map<size_t, TypeConvEntry> FromT2ToT1;




    static inline TypeConvEntry::SPtr getEntry(const std::type_info & t1,const std::type_info & t2) {
        return getInstance()->_getEntry(t1,t2);
    }

    static inline bool hasInput(const std::type_info & t1) {
        return getInstance()->_hasInput(t1);
    }

    static inline bool hasOutput(const std::type_info & t1) {
        return getInstance()->_hasOutput(t1);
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

private:
    static TypeConvFactory * getInstance() {
        static TypeConvFactory s_typeconv_instance;
        return &s_typeconv_instance;
    }

    template<class T1,class T2>
    inline void resgister_conversion(std::function<void(const T1*,T2*)> func) {
        TypeConvEntry::SPtr entry(new TypeConvEntry(helper::CanCast::create(typeid(T1)),
                                                    helper::CanCast::create(typeid(T2)),
                                                    *((ConvFunc*) &func)));

        m_entries.push_back(entry);
    }

    inline bool _hasInput(const std::type_info & t1) {
        for (unsigned i=0;i<m_entries.size();i++) {
            TypeConvEntry::SPtr conv = m_entries[i];

            if (conv->canCastInput(t1))
                return true;
        }

        return false;
    }

    inline bool _hasOutput(const std::type_info & t1) {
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

    inline TypeConvEntry::SPtr _getEntry(const std::type_info & t1,const std::type_info & t2) {
        for (unsigned i=0;i<m_entries.size();i++) {
            TypeConvEntry::SPtr conv = m_entries[i];

            if (conv->canCastInputOutput(t1,t2))
                return conv;
        }

        return NULL;
    }


private:
    std::vector<TypeConvEntry::SPtr> m_entries;

    TypeConvFactory() {}

};



}
