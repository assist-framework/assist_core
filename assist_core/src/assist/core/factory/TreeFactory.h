#pragma once

#include <memory>
#include <cstddef>
#include <iostream>
#include <unordered_set>
#include <vector>
#include <typeinfo>
#include <type_traits>
#include <functional>
#include <unordered_map>

#include <assist/core/model/Iterable.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>

#include <typeindex>

namespace assist::core {

// Base polymorphic interface for TreeFactory to inspect
class TreeFactoryBase {
public:
    virtual ~TreeFactoryBase() = default;
    virtual const std::type_info& getType() const = 0;

    virtual Iterable<TreeFactoryBase> getChilds() const = 0;
    virtual Iterable<const std::type_info> getCached() const = 0;

    // Read-only snapshot of *successful* runtime resolutions.
    struct ResolvedDispatch {
        const std::type_info* runtimeType;
        const std::type_info* handlerType;
        std::ptrdiff_t offset;
    };
    virtual std::vector<ResolvedDispatch> getResolvedDispatches() const = 0;
};

class TreeFactoryRegistry {
    template <class TagFactory, class RETURN, class... ARGS>
    friend class TreeFactory;

public:
    // One registry for every Assist DLL/EXE. An inline function-local
    // singleton would create separate registries across MSVC module
    // boundaries; registrations in plugins would then be invisible to clients.
    static TreeFactoryRegistry& get();

    const std::unordered_map<std::type_index, std::shared_ptr<TreeFactoryBase> > & getFactories() const { return m_factories; }

private:
    std::unordered_map<std::type_index, std::shared_ptr<TreeFactoryBase> > m_factories;

    TreeFactoryRegistry() {}
};

/**
 * TreeFactory:
 *  - TagFactory : class concrète (utilisée pour typage si nécessaire)
 *  - RETURN         : type de retour des callbacks
 *  - ARGS...        : paramètres additionnels passés aux callbacks
 */
template <class TagFactory, class RETURN, class... ARGS>
class TreeFactory : public TreeFactoryBase {
public:
    using SPtr = std::shared_ptr<TreeFactory>;
    // stored generic function that expects a pointer to the factory node's type
    using Handler = std::function<RETURN(void*, ARGS...)>;
    using DefaultHandler = std::function<RETURN(void*, const std::type_info&, ARGS...)>;

    struct CachedHandler {
        Handler handler;
        std::ptrdiff_t offset;
        const std::type_info* handlerType = nullptr;
    };

    struct Candidate {
        TreeFactory* node;
        int depth;
        std::vector<const std::type_info*> path;
    };

    // node ctor
    TreeFactory(const std::type_info& t, Handler h)
        : m_type(t), m_handler(std::move(h)) {}

    // --- Singleton root ---
    static TreeFactory* getRoot() {
        auto it = TreeFactoryRegistry::get().m_factories.find(typeid(TagFactory));
        if (it != TreeFactoryRegistry::get().m_factories.cend()) return (TreeFactory*) it->second.get();

        std::shared_ptr<TreeFactory> res(new TreeFactory());
        TreeFactoryRegistry::get().m_factories[typeid(TagFactory)] = res;
        return res.get();
    }

    // --- accessors ---
    const std::type_info& getType() const override { return m_type; }

    Iterable<TreeFactoryBase> getChilds() const override {
        return core::makeTransformIterable<TreeFactoryBase>(m_childs,[](const SPtr & v){ return v.get(); });
    }

    Iterable<const std::type_info> getCached() const override {
        return core::makeTransformIterable<const std::type_info>(getCache(),[](const auto & v){ return v.first; });
    }

    std::vector<ResolvedDispatch> getResolvedDispatches() const override {
        std::vector<ResolvedDispatch> entries;
        entries.reserve(getCache().size());
        for (const auto& [runtimeType, cached] : getCache())
            if (runtimeType && cached.handlerType)
                entries.push_back({runtimeType, cached.handlerType, cached.offset});
        return entries;
    }

    // --- Register a handler for type T ---
    // Accepts function pointer or any callable that is invocable as RETURN(T*, ARGS...)
    template <class T, class F>
    static int add(F&& f) {
        // create wrapper Handler that will be stored in node corresponding to T
        Handler h = [func = std::forward<F>(f)](void* p, ARGS... args) -> RETURN {
            // p is expected to be already castable to T* by doInvoke
            T* tp = static_cast<T*>(p);
            if constexpr (std::is_void_v<RETURN>) {
                std::invoke(func, tp, std::forward<ARGS>(args)...);
            } else {
                return std::invoke(func, tp, std::forward<ARGS>(args)...);
            }
        };

        // A plugin can register a more specific handler after a runtime type
        // has already been resolved. Invalidate dispatch offsets whenever the
        // factory hierarchy changes.
        getCache().clear();
        core::helper::AbiCast::prewarmHierarchy(typeid(T));
        getRoot()->add_root(typeid(T), h);
        return 0;
    }

    // --- Invocation API ---
    // Call with raw pointer and runtime type info
    static inline RETURN invoke(void* data, const std::type_info& runtime_type, ARGS... args) {
        // Check cache first
        auto it = getCache().find(&runtime_type);
        if (it != getCache().cend()) {
            const auto & cached = it->second;

            // Fast path. `data` is always the complete-object address here.
            // The adjustment is signed because multiple/virtual inheritance
            // does not guarantee a positive base-subobject offset.
            void* cast_ptr =
                static_cast<void*>(static_cast<char*>(data) + cached.offset);
            if constexpr (std::is_void_v<RETURN>) {
                cached.handler(cast_ptr, std::forward<ARGS>(args)...);
                return;
            } else {
                return cached.handler(cast_ptr, std::forward<ARGS>(args)...);
            }
        }

        std::vector<Candidate> candidates;
        for (const auto& child : getRoot()->m_childs) {
            std::vector<const std::type_info*> path;
            child->findBest(data, runtime_type, 1, candidates, path);
        }

        if (candidates.empty()) {
            return TagFactory::defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
        }

        int best_depth = -1;

        for (auto& c : candidates) {
            best_depth = std::max(best_depth, c.depth);
        }

        std::vector<Candidate*> best_candidates;

        for (auto& c : candidates) {
            if (c.depth == best_depth) {
                best_candidates.push_back(&c);
            }
        }

        //test type of handler for ambiguity
        std::unordered_set<const std::type_info*> handlers;
        for (auto* c : best_candidates) {
            handlers.insert(&c->node->getType());
        }
        bool ambiguous = handlers.size() > 1;

        Candidate* best = best_candidates.front();

        if (!best || !best->node) {
            std::cerr << "[" << typeid(TagFactory) << "] No valid handler found for type "
                      << runtime_type
                      << std::endl;
            return TagFactory::defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
        }

        if (ambiguous) {
            std::cerr << "[" << typeid(TagFactory) << "] Ambiguous handler for type "
                      << runtime_type
                      << std::endl;

            for (auto& c : candidates) {
                if (c.depth == best_depth) {
                    std::cerr << "  candidate: ";

                    for (auto* t : c.path) {
                        std::cerr
                            << *t
                            << " -> ";
                    }

                    std::cerr
                        << c.node->getType()
                        << " depth=" << c.depth
                        << std::endl;
                }
            }
        }

        // `data` is the complete most-derived object address. Perform the
        // only object-pointer ABI cast here, once the selected handler type is
        // known.
        void* cast_ptr =
            core::helper::AbiCast::abi_dynamic_cast(
                data,
                runtime_type,
                best->node->m_type);

        if (!cast_ptr) {
            std::cerr << "[" << typeid(TagFactory)
            << "] Failed to cast runtime type "
            << runtime_type
            << " to selected handler type "
            << best->node->m_type
            << std::endl;
            return TagFactory::defaultHandler(
                data,
                runtime_type,
                std::forward<ARGS>(args)...);
        }

        // Cache the pointer adjustment relative to the complete object.
        const std::ptrdiff_t offset =
            static_cast<char*>(cast_ptr) - static_cast<char*>(data);
        getCache()[&runtime_type] = { best->node->m_handler, offset, &best->node->m_type };

        //Appel du handler choisi
        if constexpr (std::is_void_v<RETURN>) {
            best->node->m_handler(cast_ptr, std::forward<ARGS>(args)...);
        } else {
            return best->node->m_handler(cast_ptr, std::forward<ARGS>(args)...);
        }
    }

    // Call with a typed pointer.
    //
    // The incoming pointer may address a virtual/multiple-inheritance base
    // subobject (InternalDataOwner is a common example). For a polymorphic
    // object, dynamic_cast<void*> is the standard C++ operation that returns
    // the address of the complete most-derived object.
    template <class T>
    static inline RETURN invoke(T* typed_ptr, ARGS... args) {
        if (!typed_ptr) {
            return TagFactory::defaultHandler(
                nullptr,
                typeid(T),
                std::forward<ARGS>(args)...);
        }

        const std::type_info& runtime_type = typeid(*typed_ptr);

        void* complete_ptr = nullptr;
        if constexpr (std::is_polymorphic_v<std::remove_cv_t<T>>) {
            const void* complete_const = dynamic_cast<const void*>(typed_ptr);
            complete_ptr = const_cast<void*>(complete_const);
        } else {
            complete_ptr =
                const_cast<void*>(
                    static_cast<const void*>(typed_ptr));
        }

        return invoke(
            complete_ptr,
            runtime_type,
            std::forward<ARGS>(args)...);
    }

    template <class T>
    static inline RETURN invoke(std::shared_ptr<T> sp, ARGS... args) {
        return invoke(sp.get(), std::forward<ARGS>(args)...);
    }


    // --- Handler lookup ---
    static bool has_handler(void* data,const std::type_info& runtime_type) {
        // Check cache first
        if (getCache().find(&runtime_type) != getCache().cend())
            return true;

        std::vector<Candidate> candidates;

        for (const auto& child : getRoot()->m_childs) {
            std::vector<const std::type_info*> path;
            child->findBest(data, runtime_type, 1, candidates, path);
        }

        return !candidates.empty();
    }

    template <class T>
    static bool has_handler(T* typed_ptr) {
        if (!typed_ptr)
            return false;

        const std::type_info& runtime_type = typeid(*typed_ptr);

        void* complete_ptr = nullptr;
        if constexpr (std::is_polymorphic_v<std::remove_cv_t<T>>) {
            const void* complete_const = dynamic_cast<const void*>(typed_ptr);
            complete_ptr = const_cast<void*>(complete_const);
        } else {
            complete_ptr =
                const_cast<void*>(
                    static_cast<const void*>(typed_ptr));
        }

        return has_handler(complete_ptr, runtime_type);
    }

    template <class T>
    static bool has_handler(const std::shared_ptr<T>& sp) {
        return has_handler(sp.get());
    }

private:
    const std::type_info& m_type;
    Handler m_handler;
    std::vector<SPtr> m_childs;

    TreeFactory()
        : m_type(typeid(TreeFactory))
        , m_handler(nullptr)
    {}

    static std::unordered_map<const std::type_info *, CachedHandler> & getCache() {
        static std::unordered_map<const std::type_info *, CachedHandler> * s_cache_map = NULL;
        if (! s_cache_map) s_cache_map = new std::unordered_map<const std::type_info *, CachedHandler>();
        return *s_cache_map;
    }

    // Insert at root level in the correct place in the type tree
    void add_root(const std::type_info& type, Handler h) {
        bool added = false;
        // try to delegate to children if they are more specific
        for (const auto& child : m_childs) {
            if (child->canCast(type)) {
                child->add_root(type, h);
                added = true;
            }
        }

        if (!added) {
            insert_child(type, std::move(h));
        }
    }

    // Add under this node
    void add(const std::type_info& type, Handler h) {
        if (! h) {
            std::cerr << "Cannot add entry in tree factory with NULL Handler" << std::endl;
            return;
        }

        getCache().clear();

        for (const auto& child : m_childs) {
            if (child->canCast(type)) {
                child->add(type, std::move(h));
                return;
            }
        }

        if (this == getRoot()) {
            insert_child(type, std::move(h));
        } else if (this->canCast(type)) {
            insert_child(type, std::move(h));
        } else {
            // The type is not a subtype of this node's type: put at root
            getRoot()->add_root(type, std::move(h));
        }
    }

    // Create new child node and reorganize existing children under it if necessary
    void insert_child(const std::type_info& type, Handler h) {
        if (type == getType()) return;

        for (const auto& c : m_childs) {
            if (c->getType() == type)
                return;
        }

        SPtr new_child = std::make_shared<TreeFactory>(type, std::move(h));

        for (auto it = m_childs.begin(); it != m_childs.end(); ) {
            if ((*it)->canCastTo(type)) {
                new_child->m_childs.push_back(*it);
                it = m_childs.erase(it);
            } else {
                ++it;
            }
        }

        m_childs.push_back(new_child);
    }

    bool canCast(const std::type_info& from) const {
        return core::helper::AbiCast::can_UpCast(from, m_type);
    }

    bool canCastTo(const std::type_info& to) const {
        return core::helper::AbiCast::can_UpCast(m_type, to);
    }

    bool findBest(void* data,const std::type_info& runtime_type,int depth,std::vector<Candidate>& results,std::vector<const std::type_info*>& path) {
        (void)data;

        // Handler discovery only needs the type relationship. Do not perform an
        // object-pointer ABI cast while walking the tree: at this stage the
        // caller may originally have supplied a virtual/multiple-inheritance
        // base subobject, and repeatedly recasting that pointer is unnecessary.
        if (!core::helper::AbiCast::can_UpCast(runtime_type, m_type))
            return false;

        path.push_back(&m_type);

        //        results.push_back({this, depth, path});
        //        for (auto& child : m_childs) {
        //            child->findBest(data, runtime_type, depth + 1, results, path);
        //        }

        bool found_deeper = false;
        for (auto& child : m_childs) {
            if (child->findBest(data, runtime_type, depth + 1, results, path)) {
                found_deeper = true;
            }
        }

        if (!found_deeper) {
            results.push_back({this, depth, path});
        }

        path.pop_back();

        return true;
    }
};

} // namespace assist::visual
