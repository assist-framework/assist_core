#pragma once

#include <typeinfo>
#include <type_traits>

namespace assist::core::helper {

class AbiCast {
public:

    template<class T>
    static inline T * abi_dynamic_cast(void* basePtr, const std::type_info& from) {
        if constexpr (!std::is_polymorphic_v<T>)
            if (from != typeid(T)) return nullptr;
        return (T*) abi_dynamic_cast(basePtr,from,typeid(T));
    }

    template<class T>
    static inline const T * abi_dynamic_cast(const void* basePtr, const std::type_info& from) {
        if constexpr (!std::is_polymorphic_v<T>)
            if (from != typeid(T)) return nullptr;
        return (const T*) abi_dynamic_cast(basePtr,from,typeid(T));
    }

    static inline void * abi_dynamic_cast(void* basePtr, const std::type_info& from, const std::type_info& to) {
        return const_cast<void*>(
            abi_dynamic_cast(static_cast<const void*>(basePtr), from, to)
        );
    }

    static const void * abi_dynamic_cast(const void* basePtr, const std::type_info& from, const std::type_info& to);

    static bool can_UpCast(const std::type_info & from, const std::type_info & to);

    // Probe newly loaded x64 MSVC RTTI when a factory handler is added.
    static void prewarmHierarchy(const std::type_info&);

};

}
