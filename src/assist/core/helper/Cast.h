#pragma once

#include <typeinfo>
#include <memory>

namespace assist::core::helper {

//Special class to notify that a pin is asking for type conversion
class CastConversionType {};

class CanCast {
public:
    typedef std::unique_ptr<CanCast> UPtr;

    virtual bool canCast(const std::type_info &) = 0;

    virtual bool isEq(const std::type_info & p) = 0;

    virtual void doCast(const std::type_info & p,void ** obj,const void * data) = 0;

    virtual void printCastInfo() = 0;

    static UPtr create(const std::type_info & p);

    virtual const std::type_info & getTypeInfo() = 0;

    template<class T>
    static inline T * abi_down_dynamic_cast(void* basePtr, const std::type_info& from) {
        return (T*) abi_down_dynamic_cast(basePtr,from,typeid(T)); // Cast impossible
    }

    static void * abi_down_dynamic_cast(void* basePtr, const std::type_info& from, const std::type_info& to);

};

}
