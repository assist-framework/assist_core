#include <assist/core/helper/Cast.h>
#include <cxxabi.h>
#include <assist/core/helper/NameDecoder.h>

namespace assist::core::helper {

//inline bool do_upcast_hack(const __cxxabiv1::__class_type_info* from, const __cxxabiv1::__class_type_info* to, void** ptr) {
//    struct FriendlyClass : public __cxxabiv1::__class_type_info {
//        using __cxxabiv1::__class_type_info::__do_upcast;
//    };
//    return static_cast<const FriendlyClass*>(from)->__do_upcast(to, ptr);
//}

inline bool do_upcast_hack(const __cxxabiv1::__class_type_info* from,
                           const __cxxabiv1::__class_type_info* to,
                           void** ptr) {
    // Si l'objet RTTI est réellement un vmi_class_type_info, on peut appeler __do_upcast.
    if (auto * si_from = dynamic_cast<const __cxxabiv1::__si_class_type_info*>(from)) {
        struct FriendlyClass_SI : public __cxxabiv1::__si_class_type_info {
            using __cxxabiv1::__class_type_info::__do_upcast;
        };
        return static_cast<const FriendlyClass_SI*>(si_from)->__do_upcast(to, ptr);
    }

    if (auto * vmi_from = dynamic_cast<const __cxxabiv1::__vmi_class_type_info*>(from)) {
        struct FriendlyClass_VIM : public __cxxabiv1::__vmi_class_type_info {
            using __cxxabiv1::__class_type_info::__do_upcast;
        };
        return static_cast<const FriendlyClass_VIM*>(vmi_from)->__do_upcast(to, ptr);
    }

    return false;
}

void * AbiCast::abi_dynamic_cast(void* basePtr, const std::type_info& from, const std::type_info& to) {
    //same type cast
    if (from == to) return basePtr;

    // Vérifier si "from" est une classe polymorphe
    const __cxxabiv1::__class_type_info * abi_to = dynamic_cast<const __cxxabiv1::__class_type_info*>(&to);
    if (! abi_to) return nullptr;

    const __cxxabiv1::__class_type_info * abi_from = dynamic_cast<const __cxxabiv1::__class_type_info*>(&from);
    if (! abi_from) return nullptr;

    //downcast =+> dynamic_cast
    if (void * res = __cxxabiv1::__dynamic_cast(basePtr, abi_from, abi_to, -1)) return res;

    void * buffer = basePtr;
    if (do_upcast_hack(abi_from,abi_to,&buffer)) return buffer;

    return nullptr; // Cast impossible
}

const void * AbiCast::abi_dynamic_cast(const void* basePtr, const std::type_info& from, const std::type_info& to) {
    //same type cast
    if (from == to) return basePtr;

    // Vérifier si "from" est une classe polymorphe
    const __cxxabiv1::__class_type_info * abi_to = dynamic_cast<const __cxxabiv1::__class_type_info*>(&to);
    if (! abi_to) return nullptr;

    const __cxxabiv1::__class_type_info * abi_from = dynamic_cast<const __cxxabiv1::__class_type_info*>(&from);
    if (! abi_from) return nullptr;

    //downcast =+> dynamic_cast
    if (void * res = __cxxabiv1::__dynamic_cast(basePtr, abi_from, abi_to, -1)) return res;

    void * buffer = (void*) basePtr;
    if (do_upcast_hack(abi_from,abi_to,&buffer)) return buffer;

    return nullptr; // Cast impossible
}

bool AbiCast::can_dynamic_cast(const std::type_info& from, const std::type_info& to) {
    if (from == to) return true; // Même type

    // Vérifier si "to" est une classe polymorphe
    const auto* abi_to = dynamic_cast<const __cxxabiv1::__class_type_info*>(&to);
    if (!abi_to) return false;

    // Vérifier si "from" est aussi une classe polymorphe
    const auto* abi_from = dynamic_cast<const __cxxabiv1::__class_type_info*>(&from);
    if (!abi_from) return false;

    // Vérifier si un upcast est possible
    void* buffer = nullptr;
    if (from.__do_upcast(abi_to, &buffer)) return true;
    if (to.__do_upcast(abi_from, &buffer)) return true;

    // Vérifier si un downcast serait possible (simulation de __dynamic_cast)
    return false;//__cxxabiv1::__dynamic_cast(static_cast<void*>(nullptr), abi_from, abi_to, -1) != nullptr;
}


bool AbiCast::can_UpCast(const std::type_info & from, const std::type_info & to) {
    if (from == to) return true; // Même type

    // Vérifier si "to" est une classe polymorphe
    const auto* abi_to = dynamic_cast<const __cxxabiv1::__class_type_info*>(&to);
    if (!abi_to) return false;

    //        // Vérifier si "from" est aussi une classe polymorphe
    //        const auto* abi_from = dynamic_cast<const __cxxabiv1::__class_type_info*>(&from);
    //        if (!abi_from) return false;

    // Vérifier si un upcast est possible
    void* buffer = nullptr;
    if (from.__do_upcast(abi_to, &buffer)) return true;
    //        if (to.__do_upcast(abi_from, &buffer)) return true;

    // Vérifier si un downcast serait possible (simulation de __dynamic_cast)
    //        return __cxxabiv1::__dynamic_cast(static_cast<void*>(nullptr), abi_from, abi_to, -1) != nullptr;
    return false;
}
}

