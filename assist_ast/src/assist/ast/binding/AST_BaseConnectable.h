#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/ProxyLink.h>
#include <assist/ast/AstFactory.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/ast/binding/AST_BaseParams.h>

namespace assist::ast {

static bool addToMultiplex(core::InputProxy * proxy,const std::string & name) {
    if (auto c = dynamic_cast<core::TaskInput_BaseConnectable*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findSignalInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createSignalInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    } else if (auto c = dynamic_cast<core::BaseDataLinkIn*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    } else if (auto c = dynamic_cast<core::BaseDataSignal*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    } else if (auto c = dynamic_cast<core::BaseDataListInput*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    }
    return false;
}

static bool addToMultiplex(core::OutputProxy * proxy,const std::string & name) {
    if (auto c = dynamic_cast<core::BaseSignalOut*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findSignalOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createSignalOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else return false;
    } else if (auto c = dynamic_cast<core::BaseDataLinkOut*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else return false;
    } else if (auto c = dynamic_cast<core::BaseDataListOutput*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    }
    return false;
}

template<class T>
static bool connect_link(T * link, core::BaseConnectable * c, std::stringstream  & error) {
    if (auto * data = dynamic_cast<core::DataForceCast*>(c)) {
        data->setForceCast(link->getDataTypeInfo());
        link->connect(data);
        data->clearForceCast();
        if (link->isConnected(data)) return true;
    } else if (auto * data = dynamic_cast<core::BaseDataSignal*>(c)) {
        link->connect(data);
        if (link->isConnected(data)) return true;
    }

    error << link->getName()  << " " << core::helper::NameDecoder::decodeFullName(typeid(T)) << " can only be connected to BaseDataSignal. Provided link to : " << core::helper::NameDecoder::decodeClassName(typeid(*c)) << " " << c->getName();

    return false;
}

bool save_link(AstAttribute::SPtr attr,core::ContainerContext * ctx, core::BaseConnectable * connected_to) {
    if (ctx == connected_to->getConnectableOwner()->getContainerContext()) { // spectific case the node is directly in the same context as the group
        std::string path = AstGetConnectablePathFactory::invoke(connected_to);
        attr->addConnectionPath(path);
        return true;
    } else {
        auto lca = core::BaseNodeContext::findLCA(ctx,connected_to->getConnectableOwner()->getContainerContext());
        auto dest_ctx = connected_to->getConnectableOwner()->getContainerContext();
        while (dest_ctx && dest_ctx->getParent() !=  lca) dest_ctx = dest_ctx->getParent();

        if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(dest_ctx)) {
            auto p_out = node_ctx->findExportedAsOutput(connected_to);
            if (p_out) {
                std::string path = std::string(node_ctx->getName()) + "." + p_out->getName();
                attr->addConnectionPath(path);
                return true;
            }
        }
    }
}

bool save_proxies(core::BaseConnectable * c,AstAttribute::SPtr attr) {
    bool res = false;
    //Export in context
    if (auto node = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext())) {
        if (auto p = node->findExportedAsInput(c)) {
            res = true;
            attr->setInProxyExport(p->getName());

            if (auto m = p->getMultiplex()) {
                attr->addInMultiplexExport(m->getName());
            }
        }

        if (auto p = node->findExportedAsOutput(c)) {
            res = true;
            attr->setOutProxyExport(p->getName());

            if (auto m = p->getMultiplex()) {
                attr->addOutMultiplexExport(m->getName());
            }
        }
    }
    return res;
}

bool load_proxies(core::BaseConnectable * c,AstAttribute::SPtr attr) {
    bool res = false;
    if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext())) {
        if (attr->isInProxyExported()) {
            auto proxy = c->exportInputToContext(ctx,attr->getInProxyExport());
            res = true;
            if (! proxy) {
                std::cerr << "[AST] Cannot export proxy " << c->getName() << " as " <<  attr->getInProxyExport() << std::endl;
                return false;
            }
            for (auto m : attr->getInMultiplexExport()) {
                if (! addToMultiplex(proxy,m)) {
                    std::cerr << "[AST] cannot add proxy " << proxy->getName() << " to multiplex "<< std::endl;
                }
            }

        }

        if (attr->isOutProxyExported()) {
            auto proxy = c->exportOutputToContext(ctx,attr->getOutProxyExport());
            res = true;
            if (! proxy) {
                std::cerr << "[AST] Cannot export proxy " << c->getName() << " as " <<  attr->getOutProxyExport() << std::endl;
                return false;
            }
            for (auto m : attr->getOutMultiplexExport()) {
                if (! addToMultiplex(proxy,m)) {
                    std::cerr << "[AST] cannot add proxy " << proxy->getName() << " to multiplex "<< std::endl;
                }
            }
        }
    }
    return res;
}

bool save_value(core::BaseData * c, AstAttribute::SPtr attr) {
    if (AstSaveStatus * s = c->internalData().get<AstSaveStatus>()) {
        return s->setAstValue(c,attr);
    }

    if (c->getNbModification() == 0) return false;

    std::string value = c->getValueString();
    if (value == c->getDefaultValueString()) return false;
    attr->setValue(value);
    return true;
}

template<class LINK>
bool load_connections(LINK * l, AstAttribute::SPtr attr) {
    return true;
}

template<class LINK>
bool save_connections(LINK * l, AstAttribute::SPtr attr) {
    if (! l->getLinked()) return false;

    auto ctx = l->getConnectableOwner()->getContainerContext();
    auto connected_to = l->getLinked();
    return save_link(attr,ctx,connected_to);
}

namespace AST_BaseDataLinkIn {

    static bool save(core::BaseDataLinkIn* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr) | save_connections(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkIn* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr) | load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[lOADER] BaseDataLinkOut cannot have value field : " << attr->getValue() << std::endl;;
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataLinkIn>(&load);
        AstSaveFactory::add<core::BaseDataLinkIn>(&save);
        AstConnectFactory::add<core::BaseDataLinkIn>(&connect_link<core::BaseDataLinkIn>);
    }

}

namespace AST_BaseDataLinkOut {

    static bool save(core::BaseDataLinkOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr) | save_connections(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;
        if (load_proxies(c,attr) | load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[lOADER] BaseDataLinkOut cannot have value field : " << attr->getValue() << std::endl;;
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataLinkOut>(&load);
        AstSaveFactory::add<core::BaseDataLinkOut>(&save);
        AstConnectFactory::add<core::BaseDataLinkOut>(&connect_link<core::BaseDataLinkOut>);
    }

}

namespace AST_BaseDataLinkInOut {

    static bool save(core::BaseDataLinkInOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_value(c,attr) | save_proxies(c,attr) | save_connections(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkInOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;
        if (load_proxies(c,attr) | load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            c->setValueString(attr->getValue());
            c->internalData().get_or_create<AstSaveStatus>(attr->getValue(), AstSaveStatus::MODE_NORMAL);
            attr->bind(c);
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataLinkInOut>(&load);
        AstSaveFactory::add<core::BaseDataLinkInOut>(&save);
        AstConnectFactory::add<core::BaseDataLinkInOut>(&connect_link<core::BaseDataLinkInOut>);
    }

}

namespace AST_BaseSignalOut {

    static bool save(core::BaseSignalOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr)) {
            attr->bind(c);
            pc->addAttribute(attr);
        }

        return true;
    }

    static bool load(core::BaseSignalOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;
        if (load_proxies(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[lOADER] BaseSignalOut cannot have value field : " << attr->getValue() << std::endl;
        }

        if (attr->hasConnection()) {
            std::cerr << "[lOADER] BaseSignalOut cannot have connection " << std::endl;
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseSignalOut>(&load);
        AstSaveFactory::add<core::BaseSignalOut>(&save);
    }

}

namespace AST_BaseDataListInput {

    static bool save(core::BaseDataListInput* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        bool add = save_proxies(c,attr);

        //connections in context
        for (unsigned i=0;i<c->getLinked().size();i++) {
            add |= save_link(attr,c->getConnectableOwner()->getContainerContext(),c->getLinked()[i]);
        }

        if (add) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataListInput* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr) | load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[lOADER] BaseDataListInput cannot have value field : " << attr->getValue() << std::endl;;
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataListInput>(&load);
        AstSaveFactory::add<core::BaseDataListInput>(&save);
        AstConnectFactory::add<core::BaseDataListInput>(&connect_link<core::BaseDataListInput>);
    }
}

namespace AST_BaseDataListOutput {

    static bool save(core::BaseDataListOutput* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        bool add = save_proxies(c,attr);

        //connections in context
        for (unsigned i=0;i<c->getLinked().size();i++) {
            add |= save_link(attr,c->getConnectableOwner()->getContainerContext(),c->getLinked()[i]);
        }

        if (add) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataListOutput* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr) | load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[lOADER] BaseDataListOutput cannot have value field : " << attr->getValue() << std::endl;;
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataListOutput>(&load);
        AstSaveFactory::add<core::BaseDataListOutput>(&save);
        AstConnectFactory::add<core::BaseDataListOutput>(&connect_link<core::BaseDataListOutput>);
    }
}

namespace AST_BaseDataOut {

    static bool save(core::BaseDataOut * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        bool add = save_proxies(c,attr);

        if (add) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataOut * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasConnection()) {
            std::cerr << "[lOADER] BaseDataOut cannot have connections " << std::endl;;
        }

        if (attr->hasValue()) {
            std::cerr << "[lOADER] BaseDataOut cannot have value field : " << attr->getValue() << std::endl;;
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataOut>(&load);
        AstSaveFactory::add<core::BaseDataOut>(&save);
    }

}

namespace AST_TaskInput_BaseConnectable {

    bool save(core::TaskInput_BaseConnectable* c, AstElement * elmt) {

        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        bool add = save_proxies(c,attr);

        std::unordered_set<core::BaseConnectable*> connected;
        for (auto it = c->getConnectectedSignals().cbegin();it!=c->getConnectectedSignals().cend();it++) {
            if (auto owner = dynamic_cast<core::BaseConnectable*>((*it)->getOwner())) {
                connected.insert(owner);
            }
        }

        //connections in context
        for (auto linked : connected) {
            add |= save_link(attr,c->getConnectableOwner()->getContainerContext(),linked);
        }


        if (add) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    bool load(core::TaskInput_BaseConnectable * c, AstElement * elmt) {

        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr) | load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[lOADER] TaskInput_BaseConnectable cannot have value field : " << attr->getValue() << std::endl;;
        }

//        auto attr = component->Attribute(c->getName());
//        if (! attr) return true;

//        std::string value = attr->get();

//        auto tokens = read_links(c,c->getConnectableOwner()->getContainerContext(),component->getRoot(),BaseConnectionLoading::splitLinks(value));
//        if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext()))
//            tokens = export_connectable(c,ctx,tokens);

//        if (! tokens.empty()) {
//            std::cerr << "[AST] " << c->getName() << " cannot read attribute " << attr->Value() << " tokens : " << std::endl;
//            for (auto t : tokens) std::cerr << " " << t << std::endl;
//        }

//        attr->bind(c);
        return true;
    }

    bool isConnected(core::TaskInput_BaseConnectable * link,core::BaseDataSignal * node) {
        auto & c = link->getConnectectedSignals();
        if (c.find(&node->signal_modification) != c.cend()) return true;
        if (c.find(&node->signal_validation) != c.cend()) return true;
        if (c.find(&node->signal_invalidation) != c.cend()) return true;
        return false;
    }

    bool isConnected(core::TaskInput_BaseConnectable * link,core::BaseSignalOut* signal) {
        auto & c = link->getConnectectedSignals();
        if (c.find(signal->getSignal()) != c.cend()) return true;
        return false;
    }

    static bool connect_signal(core::TaskInput_BaseConnectable * link, core::BaseConnectable * c, std::stringstream  & error) {
        if (auto * node = dynamic_cast<core::BaseDataSignal*>(c)) {
            node->connect(link);//->connect(&node->signal_modification);
            if (isConnected(link,node)) return true;

            error << "Cannot connect task data " << link->getName() << " with " << node->getName();
        } else if (auto * pin = dynamic_cast<core::BaseSignalOut*>(c)) {
            pin->connect(link);
            if (isConnected(link,pin)) return true;

            error << "Cannot connect task signal " << link->getName() << " with " << pin->getName();
        } else {
            error << link->getName() << " core::TaskInput_BaseConnectable can only be connected to BaseDataSignal or BaseSignalOut. Provided link to : " << core::helper::NameDecoder::decodeClassName(typeid(*c)) << " " << c->getName();
        }

        return false;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::TaskInput_BaseConnectable>(&load);
        AstSaveFactory::add<core::TaskInput_BaseConnectable>(&save);
        AstConnectFactory::add<core::TaskInput_BaseConnectable>(&connect_signal);
    }
}
}

