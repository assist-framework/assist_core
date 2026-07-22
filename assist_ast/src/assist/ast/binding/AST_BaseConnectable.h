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

void save_link(AstAttribute::SPtr attr,core::ContainerContext * ctx, core::BaseConnectable * c) {
    if (ctx == c->getConnectableOwner()->getContainerContext()) { // spectific case the node is directly in the same context as the group
        std::string path = AstGetConnectablePathFactory::invoke(c);
        attr->addConnectionPath(path);
    } else {
        auto lca = core::BaseNodeContext::findLCA(ctx,c->getConnectableOwner()->getContainerContext());
        auto dest_ctx = c->getConnectableOwner()->getContainerContext();
        while (dest_ctx && dest_ctx->getParent() !=  lca) dest_ctx = dest_ctx->getParent();

        if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(dest_ctx)) {
            auto p_out = node_ctx->findExportedAsOutput(c);
            if (p_out) {
                std::string path = std::string(node_ctx->getName()) + "." + p_out->getName();
                attr->addConnectionPath(path);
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
bool save_link(LINK * l, AstAttribute::SPtr attr) {
    if (l->getLinked()) {
        //Connection in context
        save_link(attr,l->getConnectableOwner()->getContainerContext(),l->getLinked());
        return true;
    }
    return false;
}

namespace AST_BaseDataLinkIn {

    static bool save(core::BaseDataLinkIn* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create();

        bool add = save_proxies(c,attr) | save_link(c,attr);
        if (add) {
            pc->addAttribute(c->getName(),attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkIn* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        load_proxies(c,attr);
        attr->bind(c);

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

        auto attr = AstAttribute::create();

        bool add = save_proxies(c,attr) | save_link(c,attr);
        if (add) {
            pc->addAttribute(c->getName(),attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        load_proxies(c,attr);

        attr->bind(c);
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

        auto attr = AstAttribute::create();
        bool add = save_value(c,attr) | save_proxies(c,attr) | save_link(c,attr);

        if (add) {
            pc->addAttribute(c->getName(),attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkInOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr)) {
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

        auto attr = AstAttribute::create();
        bool add = save_proxies(c,attr);

        if (add) {
            attr->bind(c);
            pc->addAttribute(c->getName(),attr);
        }

        return true;
    }

    static bool load(core::BaseSignalOut* c, AstElement * component) {
        auto attr = component->Attribute(c->getName());
        if (! attr) return true;

        std::string value = attr->get();

        auto tokens = read_links(c,c->getConnectableOwner()->getContainerContext(),component->getRoot(),BaseConnectionLoading::splitLinks(value));
        if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext()))
            tokens = export_connectable(c,ctx,tokens);

        if (! tokens.empty()) {
            std::cerr << "[AST] " << c->getName() << " cannot read attribute " << attr->Value() << " tokens : " << std::endl;
            for (auto t : tokens) std::cerr << " " << t << std::endl;
        }

        attr->bind(c);
        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseSignalOut>(&load);
        AstSaveFactory::add<core::BaseSignalOut>(&save);
    }

}

namespace AST_BaseDataListInput {

    static bool save(core::BaseDataListInput* c, AstElement * component) {
        std::string link;

        //Export in context
        if (auto node = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext())) {
            if (auto p = node->findExportedAsInput(c)) {
                link += std::string("#in:") + p->getName();

                if (auto m = p->getMultiplex()) {
                    if (!link.empty()) link+= ";";
                    link += std::string("}in:") + m->getName();
                }
            }
        }

        //connections in context
        for (unsigned i=0;i<c->getLinked().size();i++) {
            BaseConnectionLoading::appendPathToOutput(link,c->getConnectableOwner()->getContainerContext(),c->getLinked()[i]);
        }

        if (! link.empty())
            component->addAttribute(c->getName(),link)->bind(c);

        return true;
    }

    static bool load(core::BaseDataListInput* c, AstElement * component) {
        auto attr = component->Attribute(c->getName());
        if (! attr) return true;

        std::string value = attr->get();

        // auto connections=BaseConnectionLoading::splitLinks(value);
        // if (!connections.empty()) {
        //     for (unsigned i=0;i<connections.size();i++) {
        //         component->getRoot()->add_connection(BaseConnectionLoading::SPtr(new LinkConnectionLoading(c,connections[i])));
        //     }
        //     attr->bind(c);
        //     return true;
        // }

        // return false;
        auto tokens = read_links(c,c->getConnectableOwner()->getContainerContext(),component->getRoot(),BaseConnectionLoading::splitLinks(value));
        if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext()))
            tokens = export_connectable(c,ctx,tokens);

        if (! tokens.empty()) {
            std::cerr << "[AST] " << c->getName() << " cannot read attribute " << attr->Value() << " tokens : " << std::endl;
            for (auto t : tokens) std::cerr << " - " << t << std::endl;
        }

        attr->bind(c);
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

    static bool save(core::BaseDataListOutput* c, AstElement * component) {
        std::string link;

        //Export in context
        if (auto node = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext())) {
            if (auto p = node->findExportedAsOutput(c)) {
                link += std::string("#in:") + p->getName();

                if (auto m = p->getMultiplex()) {
                    if (!link.empty()) link+= ";";
                    link += std::string("}in:") + m->getName();
                }
            }
        }

        //connections in context
        for (unsigned i=0;i<c->getLinked().size();i++) {
            BaseConnectionLoading::appendPathToOutput(link,c->getConnectableOwner()->getContainerContext(),c->getLinked()[i]);
        }

        if (! link.empty())
            component->addAttribute(c->getName(),link)->bind(c);

        return true;
    }

    static bool load(core::BaseDataListOutput* c, AstElement * component) {
        auto attr = component->Attribute(c->getName());
        if (! attr) return true;

        std::string value = attr->get();

        // auto connections=BaseConnectionLoading::splitLinks(value);
        // if (!connections.empty()) {
        //     for (unsigned i=0;i<connections.size();i++) {
        //         component->getRoot()->add_connection(BaseConnectionLoading::SPtr(new LinkConnectionLoading(c,connections[i])));
        //     }
        //     attr->bind(c);
        //     return true;
        // }

        // return false;
        auto tokens = read_links(c,c->getConnectableOwner()->getContainerContext(),component->getRoot(),BaseConnectionLoading::splitLinks(value));
        if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext()))
            tokens = export_connectable(c,ctx,tokens);

        if (! tokens.empty()) {
            std::cerr << "[AST] " << c->getName() << " cannot read attribute " << attr->Value() << " tokens : " << std::endl;
            for (auto t : tokens) std::cerr << " - " << t << std::endl;
        }

        attr->bind(c);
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

    static bool save(core::BaseDataOut * c, AstElement * component) {
        std::string link;

        //Export in context
        if (auto node = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext())) {
            if (auto p = node->findExportedAsOutput(c)) {
                link += std::string("#out:") + p->getName();

                if (auto m = p->getMultiplex()) {
                    if (!link.empty()) link+= ";";
                    link += std::string("}out:") + m->getName();
                }
            }
        }

        if (AstSaveStatus * s = c->internalData().get<AstSaveStatus>()) {
            if (s->getMode() == AstSaveStatus::MODE_FORCE_SAVE) {
                link += c->getValueString();
            }
        }

        if (! link.empty())
            component->addAttribute(c->getName(),link)->bind(c);

        return true;
    }

    static bool load(core::BaseDataOut * c, AstElement * component) {
        auto attr = component->Attribute(c->getName());
        if (! attr) return true;

        std::string value = attr->get();

        auto tokens = read_links(c,c->getConnectableOwner()->getContainerContext(),component->getRoot(),BaseConnectionLoading::splitLinks(value));
        if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext()))
            tokens = export_connectable(c,ctx,tokens);

        if (! tokens.empty()) {
            std::cerr << "[AST] " << c->getName() << " cannot read attribute " << attr->Value() << " tokens : " << std::endl;
            for (auto t : tokens) std::cerr << " " << t << std::endl;
        }

        return AST_BaseData::load(c,component);
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataOut>(&load);
        AstSaveFactory::add<core::BaseDataOut>(&save);
    }

}

}

