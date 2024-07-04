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

    if (src->canAddInput(dst)) {
        src->addInput(dst);
        m_loaded = true;
        return true;
    } else if (src->canAddOutput(dst)) {
        src->addOutput(dst);
        m_loaded = true;
        return true;
    }
    return false;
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
