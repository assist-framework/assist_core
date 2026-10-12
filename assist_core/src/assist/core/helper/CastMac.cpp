#include <assist/core/helper/Cast.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <typeinfo>

namespace assist::core::helper {
namespace {

// Apple Clang emits Itanium RTTI descriptors, but Apple's public cxxabi.h
// does not expose the GNU __class_type_info / __do_upcast interfaces.
// Read ONLY the descriptor layout specified by the Itanium C++ ABI (2.9.4).
// No guessing whether arbitrary user data contains a polymorphic vtable.
struct BaseInfo {
    const std::type_info* type;
    std::ptrdiff_t offsetFlags;
};

struct Relation {
    unsigned paths = 0;
    std::ptrdiff_t offset = 0;
    bool virtualBase = false;
};

bool hasDescriptorKind(const std::type_info& type, std::string_view kind) {
    return std::string_view(typeid(type).name()).find(kind) != std::string_view::npos;
}

void inspect(const std::type_info& current,
             const std::type_info& target,
             std::ptrdiff_t offset,
             bool virtualBase,
             Relation& result,
             unsigned depth) {
    if (depth > 64 || result.paths > 1) return;
    if (current == target) {
        ++result.paths;
        result.offset = offset;
        result.virtualBase = virtualBase;
        return;
    }

    const auto* bytes = reinterpret_cast<const unsigned char*>(&current);
    // The standard type_info base occupies the first part of both descriptors.
    if (hasDescriptorKind(current, "__si_class_type_info")) {
        const std::type_info* base = nullptr;
        std::memcpy(&base, bytes + sizeof(std::type_info), sizeof(base));
        if (base) inspect(*base, target, offset, virtualBase, result, depth + 1);
    } else if (hasDescriptorKind(current, "__vmi_class_type_info")) {
        std::uint32_t count = 0;
        std::memcpy(&count, bytes + sizeof(std::type_info) + sizeof(std::uint32_t),
                    sizeof(count));
        if (count > 256) return;
        for (std::uint32_t i = 0; i < count; ++i) {
            BaseInfo base{};
            std::memcpy(&base,
                        bytes + sizeof(std::type_info) + 2 * sizeof(std::uint32_t)
                              + i * sizeof(BaseInfo),
                        sizeof(base));
            constexpr auto virtualFlag = std::ptrdiff_t{1};
            constexpr auto publicFlag = std::ptrdiff_t{2};
            if (!base.type || !(base.offsetFlags & publicFlag)) continue;
            const bool isVirtual = (base.offsetFlags & virtualFlag) != 0;
            const std::ptrdiff_t displacement = base.offsetFlags >> 8;
            inspect(*base.type, target, offset + (isVirtual ? 0 : displacement),
                    virtualBase || isVirtual, result, depth + 1);
        }
    }
}

// The Itanium ABI encodes a virtual base offset as a signed displacement to
// a vbase-offset slot relative to the address point of the *current subobject*
// vtable. This offset is runtime-specific, unlike ordinary nonvirtual bases.
// A type with virtual inheritance necessarily has a vptr for this adjustment.
// This operation is intentionally limited to an already validated, unique,
// public upcast path from the supplied complete-object pointer.
const char* followVirtualPath(const std::type_info& current,
                              const std::type_info& target,
                              const char* object,
                              unsigned depth) {
    if (depth > 64 || !object) return nullptr;
    if (current == target) return object;
    const auto* bytes = reinterpret_cast<const unsigned char*>(&current);
    if (hasDescriptorKind(current, "__si_class_type_info")) {
        const std::type_info* base = nullptr;
        std::memcpy(&base, bytes + sizeof(std::type_info), sizeof(base));
        return base ? followVirtualPath(*base, target, object, depth + 1) : nullptr;
    }
    if (!hasDescriptorKind(current, "__vmi_class_type_info")) return nullptr;

    std::uint32_t count = 0;
    std::memcpy(&count, bytes + sizeof(std::type_info) + sizeof(std::uint32_t),
                sizeof(count));
    if (count > 256) return nullptr;
    for (std::uint32_t i = 0; i < count; ++i) {
        BaseInfo base{};
        std::memcpy(&base,
                    bytes + sizeof(std::type_info) + 2 * sizeof(std::uint32_t)
                          + i * sizeof(BaseInfo), sizeof(base));
        constexpr auto virtualFlag = std::ptrdiff_t{1};
        constexpr auto publicFlag = std::ptrdiff_t{2};
        if (!base.type || !(base.offsetFlags & publicFlag)) continue;

        const auto displacement = base.offsetFlags >> 8;
        std::ptrdiff_t adjustment = displacement;
        if (base.offsetFlags & virtualFlag) {
            // A virtual-base edge implies a polymorphic layout with a vptr.
            const void* addressPoint = nullptr;
            std::memcpy(&addressPoint, object, sizeof(addressPoint));
            if (!addressPoint) return nullptr;
            const char* slot = static_cast<const char*>(addressPoint) + displacement;
            std::memcpy(&adjustment, slot, sizeof(adjustment));
        }

        if (const char* adjusted =
                followVirtualPath(*base.type, target, object + adjustment,
                                  depth + 1)) {
            return adjusted;
        }
    }
    return nullptr;
}

Relation relation(const std::type_info& from, const std::type_info& to) {
    Relation result;
    inspect(from, to, 0, false, result, 0);
    return result;
}
} // namespace

void AbiCast::prewarmHierarchy(const std::type_info&) {}

bool AbiCast::can_UpCast(const std::type_info& from,
                         const std::type_info& to) {
    return from == to || relation(from, to).paths == 1;
}

const void* AbiCast::abi_dynamic_cast(const void* ptr,
                                      const std::type_info& from,
                                      const std::type_info& to) {
    if (!ptr) return nullptr;
    if (from == to) return ptr;

    const auto result = relation(from, to);
    // Reject ambiguous/private/down/cross-casts. Only a unique public upcast
    // may adjust the pointer; a virtual base uses its vbase-offset table entry.
    if (result.paths != 1) return nullptr;
    if (result.virtualBase)
        return followVirtualPath(from, to, static_cast<const char*>(ptr), 0);
    return static_cast<const char*>(ptr) + result.offset;
}

} // namespace assist::core::helper
