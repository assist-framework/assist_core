#pragma once

#include <memory>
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

    virtual bool hasHandler() const = 0;
};

class TreeFactoryRegistry {
    template <class TagFactory, class RETURN, class... ARGS>
    friend class TreeFactory;

public:
    static TreeFactoryRegistry& get() {
        static TreeFactoryRegistry instance;
        return instance;
    }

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
        unsigned offset;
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

    bool hasHandler() const override { return m_handler != nullptr; }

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

            //fast cast with offset
            void* cast_ptr = (char*) data + cached.offset;
            if constexpr (std::is_void_v<RETURN>) {
                cached.handler(cast_ptr, std::forward<ARGS>(args)...);
                return;
            } else {
                return cached.handler(cast_ptr, std::forward<ARGS>(args)...);
            }
        }

        std::vector<Candidate> candidates;
        for (const auto& child : getRoot()->m_childs) {
            if (child->canCast(runtime_type)) {
                std::vector<const std::type_info*> path;
                child->findBest(data, runtime_type, 1, candidates, path);
            }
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
            std::cerr << "[" << core::helper::NameDecoder::decodeFullName(typeid(TagFactory)) << "] No valid handler found for type "
                      << core::helper::NameDecoder::decodeFullName(runtime_type)
                      << std::endl;
            return TagFactory::defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
        }

        if (ambiguous) {
            std::cerr << "[" << core::helper::NameDecoder::decodeFullName(typeid(TagFactory)) << "] Ambiguous handler for type "
                      << core::helper::NameDecoder::decodeFullName(runtime_type)
                      << std::endl;

            for (auto& c : candidates) {
                if (c.depth == best_depth) {
                    std::cerr << "  candidate: ";

                    for (auto* t : c.path) {
                        std::cerr
                            << core::helper::NameDecoder::decodeFullName(*t)
                            << " -> ";
                    }

                    std::cerr
                        << core::helper::NameDecoder::decodeFullName(c.node->getType())
                        << " depth=" << c.depth
                        << std::endl;
                }
            }
        }

        //cast data for the handler
        void* cast_ptr = core::helper::AbiCast::abi_dynamic_cast(data, runtime_type, best->node->m_type);

        // Save handler in cache with cast offset
        unsigned offset = (char *) cast_ptr - (char *) data;
        getCache()[&runtime_type] = { best->node->m_handler, offset};

        //Appel du handler choisi
        if constexpr (std::is_void_v<RETURN>) {
            best->node->m_handler(cast_ptr, std::forward<ARGS>(args)...);
        } else {
            return best->node->m_handler(cast_ptr, std::forward<ARGS>(args)...);
        }
    }

    // Call with typed pointer (will compute runtime type and do abi_dynamic_cast)
    template <class T>
    static inline RETURN invoke(T* typed_ptr, ARGS... args) {
        const std::type_info& runtime_type = typeid(*typed_ptr);
        void* real_ptr = core::helper::AbiCast::abi_dynamic_cast(static_cast<void*>(typed_ptr), typeid(T), runtime_type);
        // real_ptr should be pointer to the actual most-derived object, but we keep original pointer too when doing casts
        return invoke(real_ptr ? real_ptr : static_cast<void*>(typed_ptr), runtime_type, std::forward<ARGS>(args)...);
    }

    template <class T>
    static inline RETURN invoke(std::shared_ptr<T> sp, ARGS... args) {
        return invoke(sp.get(), std::forward<ARGS>(args)...);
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

    // Dispatch invocation to best child or call our handler
    RETURN doInvoke(void* data, const std::type_info& runtime_type, ARGS... args) {
        // Descend to a more specialized child if possible
        for (const auto& child : m_childs) {
            if (child->canCast(runtime_type)) {
                return child->doInvoke(data, runtime_type, std::forward<ARGS>(args)...);
            }
        }

        // Attempt to cast data to this node type
        void* data_cast = core::helper::AbiCast::abi_dynamic_cast(data, runtime_type, m_type);
        if (!data_cast) {
            return TagFactory::defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
        }

        // We have a casted pointer to this node's declared type -> call handler
        if (!m_handler) {
            return TagFactory::defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
        }

        if constexpr (std::is_void_v<RETURN>) {
            m_handler(data_cast, std::forward<ARGS>(args)...);
            return;
        } else {
            return m_handler(data_cast, std::forward<ARGS>(args)...);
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

    // // wrapper around your helper to check upcast possibility
    // static inline bool canUpCast(const std::type_info& from, const std::type_info& to) {
    //     return core::helper::AbiCast::can_UpCast(from, to);
    // }

    void findBest(void* data,const std::type_info& runtime_type,int depth,std::vector<Candidate>& results,std::vector<const std::type_info*>& path) {
        if (core::helper::AbiCast::abi_dynamic_cast(data, runtime_type, m_type) == NULL)
            return;

        path.push_back(&m_type);

        bool found_deeper = false;
        for (auto& child : m_childs) {
            if (child->canCast(runtime_type)) {
                found_deeper = true;
                child->findBest(data, runtime_type, depth + 1, results, path);
            }
        }

        if (!found_deeper && m_handler)
        {
            results.push_back({this, depth, path});
        }

        path.pop_back();
    }
};

} // namespace assist::visual
