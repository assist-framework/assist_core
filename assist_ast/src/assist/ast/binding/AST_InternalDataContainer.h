#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstPluginState.h>

namespace assist::ast {

namespace AST_InternalDataContainer {

    class AstInternalDataCallback : public assist::core::CreationCallback {
    public:
        typedef std::shared_ptr<AstInternalDataCallback> SPtr;

        AstInternalDataCallback(core::InternalDataContainer * c,const std::vector<AstInternalDataElement::SPtr> & elmts) {
            for (auto e : elmts) {
                if (e && !AstPluginState::isViewPluginElement(e.get()))
                    m_loadedElements.insert(e);
            }

            for (auto it=c->cbegin();it!=c->cend();it++) {
                auto ptr = it->second.get();
                const std::type_info & type = typeid(*ptr);
                componentCreated(ptr,type);
            }
        }

        virtual ~AstInternalDataCallback() {}

        bool empty() override { return m_loadedElements.empty(); }

        bool has(const std::string & type) override {
            for (auto c : m_loadedElements) {
                if (c->getClassName() == type) return true;
            }
            return false;
        }

        void componentCreated(void * po,const std::type_info & t) override {
            if (m_loadedElements.empty()) return;
            for (auto it = m_loadedElements.begin(); it != m_loadedElements.end(); ++it) {
                auto& c = *it;
                if (c->getClassName() == assist::core::helper::NameDecoder::decodeClassName(t)) {
                    if (AstLoadFactory::invoke(po, t, c.get()))
                        c->bind(po);
                    m_loadedElements.erase(it);
                    return;
                }
            }
        }

        static SPtr create(core::InternalDataContainer * c,AstInternalDataElement * e) {
            return SPtr(new AstInternalDataCallback(c, e->getChilds()));
        }

    private:
        std::unordered_set<AstInternalDataElement::SPtr> m_loadedElements;
    };

    static bool save(core::InternalDataContainer * c, AstElement * elmt) {
        auto parent = elmt->as<AstInternalDataElement>();
        if (!parent) return false;

        for (auto it=c->cbegin();it!=c->cend();it++) {
            auto id_elmt = AstInternalDataElement::create(it->second->getClassName());
            if (AstSaveFactory::invoke(it->second,id_elmt.get())) {
                id_elmt->bind(it->second.get());
                parent->addChild(id_elmt);
            }
        }
        AstPluginState::saveViewPlugins(parent);
        parent->bind(c);
        return true;
    }

    static bool load(core::InternalDataContainer * c, AstElement * elmt) {
        auto parent = elmt->as<AstInternalDataElement>();
        if (!parent) return false;

        // View plugins must be loaded before callbacks inspect the serialized
        // InternalData types, otherwise a GUI type provided by a view-only
        // plugin can never be created/restored.
        AstPluginState::preloadViewPlugins(parent);
        c->addNotifyer(AstInternalDataCallback::create(c,parent));
        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::InternalDataContainer>(&load);
        AstSaveFactory::add<core::InternalDataContainer>(&save);
    }

}

}
