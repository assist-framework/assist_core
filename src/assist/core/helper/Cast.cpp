#include <assist/core/helper/Cast.h>
#include <cxxabi.h>
#include <fstream>
#include <iostream>
#include <assist/core/helper/NameDecoder.h>

namespace assist::core::helper {

//This buffer is needed for the upcast function but we don't really use it. We just need that it has sufficient size
//I choose 32 int but I don't really know which size is necessary
//If I understand correctly it stores the pointer in the casted type but if we allocate only one pointer size it sometimes crashes (for complex types)
static int s_buffer_upcast_tmp[32];

class CanCast_abi : public CanCast {
public:

    CanCast_abi(const std::type_info & p, const __cxxabiv1::__class_type_info* t)
    : m_real_type(p)
    , m_type(t) {}

    bool canCast(const std::type_info & p) override {
        return p.__do_upcast(m_type,
                             (void**)&s_buffer_upcast_tmp);
    }

    bool isEq(const std::type_info & p) override {
        return *m_type == p;
    }

    void doCast(const std::type_info & info,void ** buffer,const void * data) override {
        *buffer = (void*) data;
        if (m_real_type!=info) {
            info.__do_upcast(m_type,buffer);
        }
    }

    void printCastInfo() override {
        std::cout << "Cast to " << m_type->name() << std::endl;
    }

    const std::type_info & getTypeInfo() { return m_real_type; }

private:
    const std::type_info & m_real_type;
    const __cxxabiv1::__class_type_info* m_type;
};

class CanCast_default : public CanCast {
public:

    CanCast_default(const std::type_info & p) : m_type(p) {}

    bool canCast(const std::type_info & p) override {
        return p == m_type;
    }

    bool isEq(const std::type_info & p) override {
        return p == m_type;
    }

    //buffer is normall already of type info
    void doCast(const std::type_info & /*info*/,void ** buffer,const void * data) override {
        *buffer = (void*) data;
    }

    void printCastInfo() override {
        std::cout << "Cast to " << helper::NameDecoder::decodeFullName(m_type) << std::endl;
    }

    const std::type_info & getTypeInfo() { return m_type; }

private:
    const std::type_info & m_type;
};

CanCast::UPtr CanCast::create(const std::type_info & p) {
    const std::type_info & info = p;
    const __cxxabiv1::__class_type_info * abi_type = dynamic_cast<const __cxxabiv1::__class_type_info*>(&info);

    CanCast::UPtr caster;
    if (abi_type) caster = CanCast::UPtr(new CanCast_abi(info,abi_type));
    else caster = CanCast::UPtr(new CanCast_default(info));

    return caster;
}

void * CanCast::abi_down_dynamic_cast(void* basePtr, const std::type_info& from, const std::type_info& to) {
    //same type cast
    if (from == to) return basePtr;

    // Vérifier si "from" est une classe polymorphe
    const __cxxabiv1::__class_type_info * abi_to = dynamic_cast<const __cxxabiv1::__class_type_info*>(&to);
    if (! abi_to) return nullptr;

    void * buffer = basePtr;
    if (from.__do_upcast(abi_to,&buffer)) {
        // std::cout << "UPCAST " << basePtr << " " << core::helper::NameDecoder::decodeFullName(from) << " TO " << core::helper::NameDecoder::decodeFullName(to) << std::endl;
        return buffer;
    }

    const __cxxabiv1::__class_type_info * abi_from = dynamic_cast<const __cxxabiv1::__class_type_info*>(&from);
    if (! abi_from) return nullptr;

    //downcast =+> dynamic_cast
    if (void * res = __cxxabiv1::__dynamic_cast(basePtr, abi_from, abi_to, -1))  {
        // std::cout << "DYNAMIC CAST " << basePtr << " " << core::helper::NameDecoder::decodeFullName(from) << " TO " << core::helper::NameDecoder::decodeFullName(to) << " is -1"  << std::endl;
        return res;
    }


    // if (void * res = __cxxabiv1::__dynamic_cast(basePtr, abi_from, abi_to, 0)) {
    //     std::cout << "CAST " << basePtr << " " << core::helper::NameDecoder::decodeFullName(from) << " TO " << core::helper::NameDecoder::decodeFullName(to) << " is 0"  << std::endl;
    //     return res;
    // }

    // if (void * res = __cxxabiv1::__dynamic_cast(basePtr, abi_from, abi_to, -2))  {
    //     std::cout << "CAST " << basePtr << " " << core::helper::NameDecoder::decodeFullName(from) << " TO " << core::helper::NameDecoder::decodeFullName(to) << " is -2"  << std::endl;
    //     return res;
    // }

    // if (void * res = __cxxabiv1::__dynamic_cast(basePtr, abi_from, abi_to, -3))  {
    //     std::cout << "CAST " << basePtr << " " << core::helper::NameDecoder::decodeFullName(from) << " TO " << core::helper::NameDecoder::decodeFullName(to) << " is -3" << std::endl;
    //     return res;
    // }

    // void* result = nullptr;
    // abi_from->__do_upcast(abi_to, basePtr, (__cxxabiv1::__class_type_info::__upcast_result*) &result);



    // std::cout << "CAST " << basePtr << " " << core::helper::NameDecoder::decodeFullName(from) << " TO " << core::helper::NameDecoder::decodeFullName(to) << " is NULL " << std::endl;

    return nullptr; // Cast impossible
}


}

