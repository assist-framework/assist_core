#include <assist/core/helper/Cast.h>

#include <cxxabi.h>

#include <cstdint>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>

namespace assist::core::helper {

namespace {

using AbiClassInfo = __cxxabiv1::__class_type_info;

enum class CastRelation : std::uint8_t {
    Same,
    UpCast,
    DownCast,
    None,
    Invalid
};

struct TypePair {
    std::type_index from;
    std::type_index to;

    bool operator==(const TypePair& other) const noexcept {
        return from == other.from && to == other.to;
    }
};

struct TypePairHash {
    std::size_t operator()(const TypePair& pair) const noexcept {
        const std::size_t h1 = pair.from.hash_code();
        const std::size_t h2 = pair.to.hash_code();

        // Standard hash-combine style mixing.
        return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
    }
};

struct CastPlan {
    CastRelation relation = CastRelation::Invalid;

    // Keep the original std::type_info objects because libstdc++ exposes
    // __do_upcast through std::type_info in the API used by the existing
    // ASSIST implementation. Calling __class_type_info::__do_upcast directly
    // is not allowed with GCC 15 because that member is protected.
    const std::type_info* from_type = nullptr;
    const std::type_info* to_type = nullptr;

    const AbiClassInfo* abi_from = nullptr;
    const AbiClassInfo* abi_to = nullptr;
};

struct ThreadCastCache {
    ThreadCastCache() {
        plans.reserve(64);
    }

    std::unordered_map<TypePair, CastPlan, TypePairHash> plans;

    // Extremely cheap hot-pair cache. TreeFactory tends to query the same
    // relation repeatedly while walking/reorganizing a type hierarchy.
    const std::type_info* last_from = nullptr;
    const std::type_info* last_to = nullptr;
    CastPlan last_plan;
};

thread_local ThreadCastCache g_cast_cache;

CastPlan buildCastPlan(const std::type_info& from,
                       const std::type_info& to)
{
    if (from == to) {
        return {CastRelation::Same, &from, &to, nullptr, nullptr};
    }

    const auto* abi_from =
        dynamic_cast<const AbiClassInfo*>(&from);

    const auto* abi_to =
        dynamic_cast<const AbiClassInfo*>(&to);

    if (!abi_from || !abi_to) {
        return {CastRelation::Invalid, &from, &to, abi_from, abi_to};
    }

    // Test whether `from` derives publicly/unambiguously from `to`.
    // A null pointer is enough here because we only need the type relation,
    // not the final adjusted object address.
    void* probe = nullptr;

    if (from.__do_upcast(abi_to, &probe)) {
        return {CastRelation::UpCast, &from, &to, abi_from, abi_to};
    }

    // Preserve the previous implementation's behaviour:
    // only attempt __dynamic_cast when `to` derives from `from`.
    //
    // This deliberately does not turn arbitrary unrelated/sibling classes
    // into a dynamic cross-cast attempt, because __dynamic_cast requires a
    // polymorphic source object and std::type_info alone cannot prove that.
    probe = nullptr;

    if (to.__do_upcast(abi_from, &probe)) {
        return {CastRelation::DownCast, &from, &to, abi_from, abi_to};
    }

    return {CastRelation::None, &from, &to, abi_from, abi_to};
}

const CastPlan& castPlan(const std::type_info& from,
                         const std::type_info& to)
{
    // Pointer identity is the overwhelmingly common fast path inside one
    // process / loaded DSO set.
    if (g_cast_cache.last_from == &from &&
        g_cast_cache.last_to == &to) {
        return g_cast_cache.last_plan;
    }

    const TypePair key{std::type_index(from), std::type_index(to)};

    auto it = g_cast_cache.plans.find(key);

    if (it == g_cast_cache.plans.end()) {
        it = g_cast_cache.plans.emplace(
                                   key,
                                   buildCastPlan(from, to)
                                   ).first;
    }

    g_cast_cache.last_from = &from;
    g_cast_cache.last_to = &to;
    g_cast_cache.last_plan = it->second;

    return it->second;
}

} // namespace


const void* AbiCast::abi_dynamic_cast(
    const void* basePtr,
    const std::type_info& from,
    const std::type_info& to)
{
    if (!basePtr) {
        return nullptr;
    }

    // Same-type cast is by far the cheapest case and avoids any cache lookup.
    if (from == to) {
        return basePtr;
    }

    const CastPlan& plan = castPlan(from, to);

    switch (plan.relation) {
    case CastRelation::Same:
        return basePtr;

    case CastRelation::UpCast: {
        // The relationship is cached, but the pointer adjustment itself is
        // intentionally recomputed. For virtual bases the final address can
        // depend on the actual object/vtable and must not be represented by a
        // globally cached byte offset.
        void* adjusted = const_cast<void*>(basePtr);

        if (plan.from_type &&
            plan.from_type->__do_upcast(plan.abi_to, &adjusted)) {
            return adjusted;
        }

        return nullptr;
    }

    case CastRelation::DownCast:
        // Relationship checking has already been done once when the plan was
        // built, so repeated calls go directly to the ABI dynamic cast.
        return __cxxabiv1::__dynamic_cast(
            basePtr,
            plan.abi_from,
            plan.abi_to,
            -1
            );

    case CastRelation::None:
    case CastRelation::Invalid:
        return nullptr;
    }

    return nullptr;
}


bool AbiCast::can_UpCast(
    const std::type_info& from,
    const std::type_info& to)
{
    if (from == to) {
        return true;
    }

    return castPlan(from, to).relation == CastRelation::UpCast;
}

} // namespace assist::core::helper
