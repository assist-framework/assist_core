#include <assist/core/model/Base.h>
#include <assist/core/Context.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>



namespace assist::core {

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

}
