#include <assist/core/helper/Cast.h>
#include <cxxabi.h>
#include <assist/core/helper/NameDecoder.h>

namespace assist::core::helper {

const void * AbiCast::abi_dynamic_cast(const void* basePtr, const std::type_info& from, const std::type_info& to) {
    //same type cast
    if (from == to) return basePtr;

    // Vérifier si "from" est une classe polymorphe
    const __cxxabiv1::__class_type_info * abi_to = dynamic_cast<const __cxxabiv1::__class_type_info*>(&to);
    if (! abi_to) return nullptr;

    //upcast ==> from is a child of to (easy case)
    void* buffer = const_cast<void*>(basePtr);
    if (from.__do_upcast(abi_to, &buffer)) return buffer;

    //test down cast
    //ATTENTION !!! __cxxabiv1::__dynamic_cast needs a polymorphic class. In the other case it will segfault
    //To avoid segfault we first try to __do_upcast (safe) to -> from
    //However basePtr is a from type so it's not possible tu use __do_upcast directly
    const __cxxabiv1::__class_type_info * abi_from = dynamic_cast<const __cxxabiv1::__class_type_info*>(&from);
    if (! abi_from) return nullptr;

    //safe test even for non polymorphic base
    buffer = nullptr;
    if (to.__do_upcast(abi_from, &buffer)) {
//        std::cout << "[ABI CAST] Return true with dynamic_cast  " << core::helper::NameDecoder::decodeFullName(from) << " -> " << core::helper::NameDecoder::decodeFullName(to) << " : " << buffer << std::endl;
        return __cxxabiv1::__dynamic_cast(basePtr, abi_from, abi_to, -1);
    }

    return nullptr; // Cast impossible
}

bool AbiCast::can_UpCast(const std::type_info & from, const std::type_info & to) {
    if (from == to) return true; // Même type

    // Vérifier si "to" est une classe polymorphe
    const auto* abi_to = static_cast<const __cxxabiv1::__class_type_info*>(&to);
    if (!abi_to) return false;

    // Vérifier si un upcast est possible
    void* buffer = nullptr;
    return from.__do_upcast(abi_to, &buffer);
}
}

