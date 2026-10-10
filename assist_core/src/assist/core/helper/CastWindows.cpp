#include <assist/core/helper/Cast.h>

#include <windows.h>
#include <psapi.h>
#include <rttidata.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace assist::core::helper {
namespace {

// MSVC x64 image-relative RTTI. Keep ABI-specific layouts private.
static_assert(sizeof(void*) == 8, "MSVC RTTI decoder is x64-only");
struct Locator {
    std::uint32_t signature, offset, ctorDisplacement;
    std::uint32_t typeRva, hierarchyRva, selfRva;
};
struct Hierarchy {
    std::uint32_t signature, attributes, count, arrayRva;
};
struct Base {
    std::uint32_t typeRva, nestedCount;
    std::int32_t mdisp, pdisp, vdisp;
    std::uint32_t attributes, hierarchyRva;
};
static_assert(sizeof(Locator) == 24 && sizeof(Hierarchy) == 16 &&
              sizeof(Base) == 28);

struct Image {
    std::uintptr_t base;
    std::uint32_t size;
    template<class T> const T* at(std::uint32_t rva) const {
        if (rva > size || sizeof(T) > size - rva) return nullptr;
        return reinterpret_cast<const T*>(base + rva);
    }
    std::string decoratedName(std::uint32_t rva) const {
        constexpr auto header = std::uint32_t(2 * sizeof(void*));
        if (rva > size || header >= size - rva) return {};
        const auto* name = reinterpret_cast<const char*>(base + rva + header);
        const auto maxlen = std::min<std::size_t>(size - rva - header, 4096);
        const auto* end = static_cast<const char*>(std::memchr(name, 0, maxlen));
        if (!end || end - name < 3 || name[0] != '.' || name[1] != '?')
            return {};
        return std::string(name, end);
    }
};

struct Index {
    std::mutex mutex;
    std::unordered_set<std::uintptr_t> scanned;
    std::unordered_map<std::string, std::unordered_set<std::string>> bases;
    std::unordered_set<std::string> polymorphic;
};
Index& index() { static auto* data = new Index; return *data; }

void scan(Image image) {
    const auto* mz = image.at<IMAGE_DOS_HEADER>(0);
    if (!mz || mz->e_magic != IMAGE_DOS_SIGNATURE || mz->e_lfanew < 0) return;
    const auto* nt = image.at<IMAGE_NT_HEADERS64>(
        static_cast<std::uint32_t>(mz->e_lfanew));
    if (!nt || nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return;

    const auto* sections = IMAGE_FIRST_SECTION(nt);
    const auto start = reinterpret_cast<std::uintptr_t>(sections);
    const auto nbytes = std::uint64_t(nt->FileHeader.NumberOfSections) *
                        sizeof(IMAGE_SECTION_HEADER);
    if (start < image.base || start - image.base > image.size ||
        nbytes > image.size - (start - image.base)) return;

    auto& dst = index();
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        const auto& sec = sections[i];
        if (!(sec.Characteristics & IMAGE_SCN_MEM_READ) ||
            (sec.Characteristics & (IMAGE_SCN_MEM_WRITE | IMAGE_SCN_MEM_EXECUTE)))
            continue;
        const auto begin = sec.VirtualAddress;
        if (begin >= image.size) continue;
        const auto bytes = std::min<std::uint32_t>(
            sec.Misc.VirtualSize, image.size - begin);
        if (bytes < sizeof(Locator)) continue;

        for (std::uint32_t off = 0; off <= bytes - sizeof(Locator); off += 4) {
            const std::uint32_t rva = begin + off;
            const auto* col = image.at<Locator>(rva);
            if (!col || col->signature != 1 || col->selfRva != rva) continue;
            const auto derived = image.decoratedName(col->typeRva);
            const auto* hd = image.at<Hierarchy>(col->hierarchyRva);
            if (derived.empty() || !hd || hd->signature != 0 ||
                hd->attributes > 7 || hd->count == 0 || hd->count > 512)
                continue;
            const std::uint64_t required =
                std::uint64_t(hd->count) * sizeof(std::uint32_t);
            if (hd->arrayRva > image.size ||
                required > image.size - hd->arrayRva) continue;
            const auto* entries = image.at<std::uint32_t>(hd->arrayRva);
            const auto* first = image.at<Base>(entries[0]);
            if (!first || image.decoratedName(first->typeRva) != derived)
                continue;

            dst.polymorphic.insert(derived);
            auto& bases = dst.bases[derived];
            for (std::uint32_t n = 1; n < hd->count; ++n) {
                const auto* descriptor = image.at<Base>(entries[n]);
                if (!descriptor) continue;
                const auto baseName = image.decoratedName(descriptor->typeRva);
                // not visible, ambiguous, private/protected, non-polymorphic.
                if (baseName.empty() ||
                    (descriptor->attributes & (1u|2u|4u|8u|32u)))
                    continue;
                bases.insert(baseName);
                dst.polymorphic.insert(baseName);
            }
        }
    }
}

void refresh() {
    DWORD needed = 0;
    std::vector<HMODULE> modules(128);
    for (;;) {
        const auto allocated = DWORD(modules.size() * sizeof(HMODULE));
        if (!EnumProcessModules(GetCurrentProcess(), modules.data(), allocated, &needed))
            return;
        if (needed <= allocated) {
            modules.resize(needed / sizeof(HMODULE));
            break;
        }
        modules.resize(needed / sizeof(HMODULE) + 16);
    }

    auto& dst = index();
    for (auto module : modules) {
        const auto addr = reinterpret_cast<std::uintptr_t>(module);
        if (dst.scanned.contains(addr)) continue;
        MODULEINFO info{};
        if (!GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info)))
            continue;
        dst.scanned.insert(addr);
        scan({addr, info.SizeOfImage});
    }
}
} // namespace

void AbiCast::prewarmHierarchy(const std::type_info&) {
    auto& dst = index();
    std::lock_guard guard(dst.mutex);
    refresh();
}

bool AbiCast::can_UpCast(const std::type_info& from, const std::type_info& to) {
    if (from == to) return true;
    auto& dst = index();
    std::lock_guard guard(dst.mutex);
    refresh();
    const auto it = dst.bases.find(from.raw_name());
    return it != dst.bases.end() && it->second.contains(to.raw_name());
}

const void* AbiCast::abi_dynamic_cast(const void* ptr,
                                      const std::type_info& from,
                                      const std::type_info& to) {
    if (!ptr) return nullptr;
    if (from == to) return ptr;
    auto& dst = index();
    {
        std::lock_guard guard(dst.mutex);
        refresh();
        // A type not known to be polymorphic cannot be passed to the MSVC
        // runtime without potentially dereferencing a non-vfptr object.
        if (!dst.polymorphic.contains(from.raw_name()) ||
            !dst.polymorphic.contains(to.raw_name()))
            return nullptr;
    }

    // TreeFactory supplies a complete-object pointer + its dynamic type.
    // The raw ABI overload requires that ptr points at a polymorphic from
    // subobject with its primary vfptr at offset zero.
    return __RTDynamicCast(const_cast<void*>(ptr), 0,
        const_cast<std::type_info*>(&from),
        const_cast<std::type_info*>(&to), 0);
}

} // namespace assist::core::helper
