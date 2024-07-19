#include <assist/core/model/Base.h>
#include <assist/core/Context.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseNode.h>

namespace assist::core {

bool ConnectionLoading::load() {
    if (m_loaded) return false;

    auto src_node = core::Context::getRootContext()->getNode(m_src_id).lock();
    if (src_node == NULL) return false;

    auto dst_node = core::Context::getRootContext()->getNode(m_dst_id).lock();
    if (dst_node == NULL) return false;

    BaseConnectable * src = src_node->getConnectable(m_src_pin,m_src_type);
    if (src==NULL) return false;

    BaseConnectable * dst = dst_node->getConnectable(m_dst_pin,m_dst_type);
    if (dst==NULL) return false;


    if (m_src_type=="INPUT") {
        if (src->canAddInput(dst)) {
            src->addInput(dst);
            m_loaded = true;
            return true;
        }
    }

    if (m_src_type=="OUTPUT") {
        if (src->canAddOutput(dst)) {
            src->addOutput(dst);
            m_loaded = true;
            return true;
        }
    }

    if (m_dst_type=="INPUT") {
        if (dst->canAddInput(src)) {
            dst->addInput(src);
            m_loaded = true;
            return true;
        }
    }

    if (m_dst_type=="OUTPUT") {
        if (dst->canAddOutput(src)) {
            dst->addOutput(src);
            m_loaded = true;
            return true;
        }
    }

    //For compatibility with old param scenes
    if (src->canAddInput(dst)) {
        src->addInput(dst);
        m_loaded = true;
        std::cerr << "You are using caompatibility load of connections save/reload your scene" << std::endl;
        std::cerr << *this << std::endl;
        return true;
    } else if (src->canAddOutput(dst)) {
        src->addOutput(dst);
        m_loaded = true;
        std::cerr << "You are using caompatibility load of connections save/reload your scene" << std::endl;
        std::cerr << *this << std::endl;
        return true;
    } else if (dst->canAddInput(src)) {
        dst->addInput(src);
        m_loaded = true;
        std::cerr << "You are using caompatibility load of connections save/reload your scene" << std::endl;
        std::cerr << *this << std::endl;
        return true;
    } else if (dst->canAddOutput(src)) {
        dst->addOutput(src);
        m_loaded = true;
        std::cerr << "You are using caompatibility load of connections save/reload your scene" << std::endl;
        std::cerr << *this << std::endl;
        return true;
    }

    return false;
}

//void ConnectionLoading::printError() {
//    if (m_loaded) return;

//    auto src_node = core::Context::getRootContext()->getNode(m_src_id).lock();
//    if (src_node == NULL) std::cerr << "NO SRC NODE" << std::endl;

//    auto dst_node = core::Context::getRootContext()->getNode(m_dst_id).lock();
//    if (dst_node == NULL) std::cerr << "NO DST NODE" << std::endl;

//    BaseConnectable * src = NULL;
//    BaseConnectable * dst = NULL;

//    if (src_node) {
//        src = src_node->getConnectable(m_src_pin,m_src_type);
//        if (src == NULL) std::cerr << "NO SRC Connectable" << std::endl;
//    }

//    if (dst_node) {
//        dst = dst_node->getConnectable(m_dst_pin,m_dst_type);
//        if (dst == NULL) std::cerr << "NO DST Connectable" << std::endl;
//    }

//    if (src && dst) {
//        if (! src->canAddInput(dst)) std::cerr << "CANNOT ADDINPUT " << src->getName() << " :: " << dst->getName()  << std::endl;
//        if (! src->canAddOutput(dst)) std::cerr << "CANONT ADDOUTPUT" << std::endl;
//    }
//}

ConnectionLoading::SPtr ConnectionLoading::create(size_t id, core::helper::TreeElement::SPtr e) {
    SPtr res(new ConnectionLoading());

    res->m_src_id = id;
    e->getAttribute("src_pin",res->m_src_pin);
    e->getAttribute("src_type",res->m_src_type);

    e->getAttribute("dst_id",res->m_dst_id);
    e->getAttribute("dst_pin",res->m_dst_pin);
    e->getAttribute("dst_type",res->m_dst_type);

    return res;
}


ConnectionLoading::SPtr ConnectionLoading::create(core::helper::TreeElement::SPtr e) {
    SPtr res(new ConnectionLoading());

    e->getAttribute("src_id",res->m_src_id);
    e->getAttribute("src_pin",res->m_src_pin);
    e->getAttribute("src_type",res->m_src_type);

    e->getAttribute("dst_id",res->m_dst_id);
    e->getAttribute("dst_pin",res->m_dst_pin);
    e->getAttribute("dst_type",res->m_dst_type);

    return res;
}

bool BaseConnectable::doSaveConnection(core::helper::TreeElement::SPtr connection, BaseConnectable * c, const std::string & prefix, std::string type) {
    core::BaseNode * node = NULL;

    if (auto p = dynamic_cast<core::BaseParameter*>(c)) node = dynamic_cast<core::BaseNode *>(p->getOwner());
    else if (auto p = dynamic_cast<core::BaseDataNode*>(c)) node = p;
    else if (auto p = dynamic_cast<core::BaseDataLinkIn*>(c)) node = dynamic_cast<core::BaseNode *>(p->getOwner());
    else if (auto p = dynamic_cast<core::BaseDataLinkOut*>(c)) node = dynamic_cast<core::BaseNode *>(p->getOwner());
    else if (auto p = dynamic_cast<core::BaseDataLinkInOut*>(c)) node = dynamic_cast<core::BaseNode *>(p->getOwner());
    else if (auto p = dynamic_cast<core::BaseSignalIn*>(c)) node = dynamic_cast<core::BaseNode *>(p->getOwner());
    else if (auto p = dynamic_cast<core::BaseSignalOut*>(c)) node = dynamic_cast<core::BaseNode *>(p->getOwner());
    else if (auto p = dynamic_cast<core::BaseDataListInput*>(c)) node = dynamic_cast<core::BaseNode *>(p->getOwner());
    else {
        std::cerr << "Error cannt cast owner to node ==> cannot save connection " << std::endl;
        return false;
    }

    if (! node) {
        std::cerr << "Error cannot cast owner to node ==> cannot save connection " << std::endl;
        return false;
    }

    connection->setAttribute(prefix + "_id", node->getId());
    connection->setAttribute(prefix + "_pin", c->getName());
    connection->setAttribute(prefix + "_type", type);

    return true;
}

void BaseConnectable::save_connection(core::helper::TreeElement::SPtr parent) {
    std::vector<BaseConnectable *> in;
    getInputs(in);
    for (unsigned i=0;i<in.size();i++) {
        helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");
        if (doSaveConnection(connection, this, "src", "INPUT") && doSaveConnection(connection, in[i], "dst", "OUTPUT"))
            parent->insertEndChild(connection);
    }

    std::vector<BaseConnectable *> out;
    getOutputs(out);
    for (unsigned i=0;i<out.size();i++) {
        helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");
        if (doSaveConnection(connection, this, "src", "OUTPUT") && doSaveConnection(connection, out[i], "dst", "INPUT"))
            parent->insertEndChild(connection);
    }
}


//size_t BaseNode::getId() const {
//    return Context::getRootContext()->getId(this);
//}


void BaseLinkContainer::setLinkOwner(BaseLink * l) {
    l->m_owner = this;
}

void BaseLinkContainer::ReleaseLinkDestroy(BaseLink* l) {
    //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
    //The destruction of the pointer is supposed to be handeled by the component who created it
    //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
    //until the link is registered to the component it is supoosed to be valid
    //most of the time the pointer is a class member of this component
    l->m_owner = NULL;
}

void ParametricContainer::ReleaseParamDestroy(BaseParameter* p) {
    //This function does nothing when the shared pointer is deleted (which may happen when the param is moved to another owner)
    //The destruction of the pointer is supposed to be handeled by the component who created it
    //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
    //until the param is registered to the component it is supoosed to be valid
    //most of the time the pointer is a class member of this component
    p->m_owner = NULL;
}

void ParametricObject::setAttribute(const std::string & name, const std::string & value) {
    for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
        auto data = *it;

        if (data->getName() == name) {
            data->setValueString(value.c_str());
            return;
        }
    }
}

}
