#pragma once

#include <memory>
#include <iostream>
#include <set>
#include <vector>
#include <typeinfo>
#include <type_traits>
#include <functional>

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>

namespace assist::core {

// Base polymorphic interface for TreeFactory to inspect
class TreeFactoryBase {
public:
    virtual ~TreeFactoryBase() = default;
    virtual const std::type_info& getType() const = 0;
    virtual std::set<std::shared_ptr<TreeFactoryBase>> getChilds() const = 0;
    virtual bool hasHandler() const = 0;
};

class TreeFactoryRegistry {
public:
    static TreeFactoryRegistry& get() {
        static TreeFactoryRegistry instance;
        return instance;
    }

    void addFactory(TreeFactoryBase * factory_ptr, const std::type_info& type) {
        m_factories.push_back({factory_ptr, &type});
    }

    struct FactoryEntry {
        TreeFactoryBase * ptr;
        const std::type_info* type;
    };

    const std::vector<FactoryEntry>& getFactories() const { return m_factories; }

private:
    std::vector<FactoryEntry> m_factories;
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

    // node ctor
    TreeFactory(const std::type_info& t, Handler h)
        : m_type(t), m_handler(std::move(h)) {}

    // --- Singleton root ---
    static TreeFactory* getRoot() {
        static TreeFactory* root = nullptr;
        if (!root) root = new TreeFactory();
        return root;
    }

    // --- accessors ---
    const std::type_info& getType() const override { return m_type; }

    std::set<std::shared_ptr<TreeFactoryBase>> getChilds() const override {
        std::set<std::shared_ptr<TreeFactoryBase>> result;
        for (auto& child : m_childs) {
            result.insert(std::static_pointer_cast<TreeFactoryBase>(child));
        }
        return result;
    }

    bool hasHandler() const override {
        return m_handler != nullptr;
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

        getRoot()->add_root(typeid(T), h);
        return 0;
    }

//    // Set default fallback handler (type + pointer + args)
//    static void setDefaultHandler(DefaultHandler handler) {
//        getRoot()->m_defaultHandler = std::move(handler);
//    }

    // --- Invocation API ---
    // Call with raw pointer and runtime type info
    static inline RETURN invoke(void* data, const std::type_info& runtime_type, ARGS... args) {
        for (const auto& child : getRoot()->m_childs) {
            if (child->canCast(runtime_type)) {
                return child->doInvoke(data, runtime_type, std::forward<ARGS>(args)...);
            }
        }

        return TagFactory::defaultHandler(data, runtime_type,std::forward<ARGS>(args)...);

//        // not found in top-level children
//        std::cerr << "[TreeFactory:" << core::helper::NameDecoder::decodeFullName(typeid(TagFactory)) << "] Cannot find handler for type "
//                  << core::helper::NameDecoder::decodeFullName(runtime_type)
//                  << std::endl;

//        if (getRoot()->m_defaultHandler) {
//            if constexpr (std::is_void_v<RETURN>) {
//                getRoot()->m_defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
//                return;
//            } else {
//                return getRoot()->m_defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
//            }
//        }

//        if constexpr (!std::is_void_v<RETURN>) {
//            return RETURN();
//        }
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
    std::set<SPtr> m_childs;
//    DefaultHandler m_defaultHandler = nullptr;

    // root ctor
    TreeFactory() : m_type(typeid(TreeFactory)), m_handler(nullptr) {
        TreeFactoryRegistry::get().addFactory(this, typeid(TagFactory));
    }
    // Insert at root level in the correct place in the type tree
    void add_root(const std::type_info& type, Handler h) {
        bool added = false;
        // try to delegate to children if they are more specific
        for (const auto& child : m_childs) {
            if (canUpCast(type, child->getType())) {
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
        for (const auto& child : m_childs) {
            if (canUpCast(type, child->getType())) {
                child->add(type, std::move(h));
                return;
            }
        }

        if (this == getRoot()) {
            insert_child(type, std::move(h));
        } else if (canUpCast(type, getType())) {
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

//            std::cerr << "[TreeFactory] Error cannot cast "
//                      << core::helper::NameDecoder::decodeFullName(runtime_type)
//                      << " to "
//                      << core::helper::NameDecoder::decodeFullName(m_type)
//                      << std::endl;

//            if (m_defaultHandler) {
//                if constexpr (std::is_void_v<RETURN>) {
//                    m_defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
//                    return;
//                } else {
//                    return m_defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
//                }
//            }

//            if constexpr (std::is_void_v<RETURN>)
//                return;
//            else
//                return RETURN{};
        }

        // We have a casted pointer to this node's declared type -> call handler
        if (!m_handler) {
            return TagFactory::defaultHandler(data, runtime_type, std::forward<ARGS>(args)...);
//            // if no handler on this node, fallback to root default handler
//            if (getRoot()->m_defaultHandler) {
//                if constexpr (std::is_void_v<RETURN>) {
//                    getRoot()->m_defaultHandler(data_cast, runtime_type, std::forward<ARGS>(args)...);
//                    return;
//                } else {
//                    return getRoot()->m_defaultHandler(data_cast, runtime_type, std::forward<ARGS>(args)...);
//                }
//            }

//            if constexpr (std::is_void_v<RETURN>) return;
//            else return RETURN{};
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
        // avoid duplicate type nodes
        for (const auto& c : m_childs) {
            if (c->getType() == type) return;
        }

        SPtr new_child = std::make_shared<TreeFactory>(type, std::move(h));

        // move existing children that are subtypes of 'type' under new_child
        std::vector<SPtr> toMove;
        for (const auto& child : m_childs) {
            if (canUpCast(child->getType(), type)) {
                toMove.push_back(child);
            }
        }

        for (auto & rm : toMove) {
            new_child->m_childs.insert(rm);
            m_childs.erase(rm);
        }

        m_childs.insert(new_child);
    }

    bool canCast(const std::type_info& from) const {
        return canUpCast(from, m_type);
    }

    // wrapper around your helper to check upcast possibility
    static inline bool canUpCast(const std::type_info& from, const std::type_info& to) {
        return core::helper::AbiCast::can_UpCast(from, to);
    }
};

} // namespace assist::visual
