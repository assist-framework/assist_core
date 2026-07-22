#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>

namespace assist::ast {

namespace AST_InternalDataContainer {

    class AstInternalDataCallback : public assist::core::CreationCallback {
    public:

        typedef std::shared_ptr<AstInternalDataCallback> SPtr;

        AstInternalDataCallback(core::InternalDataContainer * c,AstElement * elmt)
        : m_loadedElements(elmt)
        {
            for (auto it=c->cbegin();it!=c->cend();it++) {
                auto ptr = it->second.get();
                const std::type_info & type = typeid(*ptr);
                componentCreated(ptr,type);
            }
        }

        virtual ~AstInternalDataCallback() {}

        bool empty() override {
            return m_loadedElements == NULL;
        }

        bool has(const std::string & type) override {
            for (auto c : m_loadedElements->childs()) {
                if (c->Value() == type) {
                    return true;
                }
            }

            return false;
        }

        void componentCreated(void * po,const std::type_info & t) override {
            if (m_loadedElements==NULL) return;

            //Find if internal data has already been loaded from view file
            for (auto c : m_loadedElements->childs()) {
                if (c->Value() == assist::core::helper::NameDecoder::decodeClassName(t)) {
                    // po->m_loadedElements = m_loadedElements->childs()[i];
                    AstLoadFactory::invoke(po,t,c);
                    return;
                }
            }
        }
        static SPtr create(core::InternalDataContainer * c,AstElement * e) {
            return SPtr(new AstInternalDataCallback(c, e));
        }

    private:
        AstElement * m_loadedElements;
    };


    static bool save(core::InternalDataContainer * c, AstElement * parent) {
        for (auto it=c->cbegin();it!=c->cend();it++) {
            AstElement * component = parent->addChild(it->second->getClassName());
            AstSaveFactory::invoke(it->second,component);
        }
        parent->bind(c);
        return true;
    }

    static bool load(core::InternalDataContainer * c, AstElement * parent) {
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

