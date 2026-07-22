#pragma once

#include <typeinfo>

namespace assist::core::helper {

class AbiCast {
public:

    template<class T>
    static inline T * abi_dynamic_cast(void* basePtr, const std::type_info& from) {
        return (T*) abi_dynamic_cast(basePtr,from,typeid(T)); // Cast impossible
    }

    template<class T>
    static inline const T * abi_dynamic_cast(const void* basePtr, const std::type_info& from) {
        return (const T*) abi_dynamic_cast(basePtr,from,typeid(T)); // Cast impossible
    }

    static inline void * abi_dynamic_cast(void* basePtr, const std::type_info& from, const std::type_info& to) {
        return const_cast<void*>(
            abi_dynamic_cast(static_cast<const void*>(basePtr), from, to)
        );
    }

    static const void * abi_dynamic_cast(const void* basePtr, const std::type_info& from, const std::type_info& to);

    static bool can_UpCast(const std::type_info & from, const std::type_info & to);

};

}
