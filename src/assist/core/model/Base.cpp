#include <assist/core/model/Base.h>
#include <assist/core/Context.h>

namespace assist::core {

void BaseDataContainer::notify_input_event(const TaskEvent::SPtr & ev) const {
    auto it = m_input_tasks.find(ExecutionKey::create(ev->getTypeInfo()));
    if (it == m_input_tasks.cend()) return;

    for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {
        BaseLink * link = it2->first;
        link->getOwner()->notify_input(link,ev.get());
    }
}

void BaseDataContainer::notify_requirement_event(const TaskEvent::SPtr & ev) const {
    auto it = m_requirement_tasks.find(ExecutionKey::create(ev->getTypeInfo()));
    if (it == m_requirement_tasks.cend()) return;

    for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {
        BaseLink * link = it2->first;
        link->getOwner()->notify_requirement(link,ev.get());
    }
}

void BaseParameter::setOwner(assist::core::ParametricContainer *owner) {
	if(owner == NULL)
		return;

    if (m_owner!=NULL) {
        m_owner->unregisterParam(this);
    }

	m_owner = owner;
	m_owner->registerParam(this);
}

BaseParameter::~BaseParameter() {
    if (m_owner)
        m_owner->unregisterParam(this);
}



//This buffer is needed for the upcast function but we don't really use it. We just need that it has sufficient size
//I choose 32 int but I don't really know which size is necessary
//If I understand correctly it stores the pointer in the casted type but if we allocate only one pointer size it sometimes crashes (for complex types)
static int s_buffer_upcast_tmp[32];

class CanCast_abi : public CanCast {
public:

    CanCast_abi(const __cxxabiv1::__class_type_info* t) : m_type(t) {}

    bool canCast(const std::type_info & p) override {
        return p.__do_upcast(m_type,
                             (void**)&s_buffer_upcast_tmp);
    }

    bool isEq(const std::type_info & p) override {
        return *m_type == p;
    }

private:
    const __cxxabiv1::__class_type_info* m_type;
};

class CanCast_default : public CanCast {
public:

    CanCast_default(const std::type_info & p) : m_type(p) {}

    bool canCast(const std::type_info & p) override {
        return p == m_type;
    }

    bool isEq(const std::type_info & p) override {
        return p == m_type;
    }

private:
    const std::type_info & m_type;
};

CanCast::UPtr CanCast::create(const std::type_info & p) {
    const std::type_info & info = p;
    const __cxxabiv1::__class_type_info * abi_type = dynamic_cast<const __cxxabiv1::__class_type_info*>(&info);

    CanCast::UPtr caster;
    if (abi_type) caster = CanCast::UPtr(new CanCast_abi(abi_type));
    else caster = CanCast::UPtr(new CanCast_default(info));

    return caster;
}

}
