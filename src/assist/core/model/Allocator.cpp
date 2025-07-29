#include <assist/core/model/Allocator.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

ParamsContainer* Initializer::as_params_container() {
    return dynamic_cast<ParamsContainer*>(this);
}

BaseLinkContainer * Initializer::as_link_container() {
    return dynamic_cast<BaseLinkContainer*>(this);
}

TaskContainer * Initializer::as_task_container() {
    return dynamic_cast<TaskContainer*>(this);
}

BaseAllocator::UPtr BaseAllocator::create(std::function<void()> create, std::function<void()> destroy) {
    return BaseAllocator::UPtr(new BaseAllocator(create,destroy));
}

BaseAllocator::UPtr BaseAllocator::create_SignalIn(BaseLinkContainer * owner,BaseSignalIn * s) {
    auto create = [owner,s]() {
        std::shared_ptr<BaseSignalIn> sptr(s,[](BaseSignalIn * s){
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handeled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supoosed to be valid
            //most of the time the pointer is a class member of this component
            s->notify_delete_to_listeners();
            s->clear_input_output();
        });

        owner->m_links_signal_in.push_back(sptr);
    };


    auto destroy = [owner,s]() {
        // std::cout << "delete_SignalIn_callback" << std::endl;
        for (auto it=owner->m_links_signal_in.cbegin();it!=owner->m_links_signal_in.cend();it++) {
            if ((*it).get() == s) {
                owner->m_links_signal_in.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create,destroy);
}


BaseAllocator::UPtr BaseAllocator::create_SignalOut(BaseLinkContainer * owner, BaseSignalOut * s) {
    auto create = [owner, s]() {
        std::shared_ptr<BaseSignalOut> sptr(s, [](BaseSignalOut* s) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supposed to be valid
            //most of the time the pointer is a class member of this component
            s->notify_delete_to_listeners();
            s->clear_input_output();
        });

        owner->m_signals_out.push_back(sptr);
    };

    auto destroy = [owner, s]() {
        // std::cout << "delete_SignalOut_callback" << std::endl;
        for (auto it = owner->m_signals_out.begin(); it != owner->m_signals_out.end(); ++it) {
            if (it->get() == s) {
                owner->m_signals_out.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create, destroy);
}

BaseAllocator::UPtr BaseAllocator::create_InputLink(BaseLinkContainer* owner, BaseDataLinkIn* s) {
    auto create = [owner, s]() {
        std::shared_ptr<BaseDataLinkIn> sptr(s, [](BaseDataLinkIn* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supposed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();
            l->clear_input_output();
            // l->delInput(NULL); // Commenté comme dans ton code
        });

        owner->m_links_input.push_back(sptr);
    };

    auto destroy = [owner, s]() {
        // std::cout << "delete_InputLink_callback" << std::endl;
        for (auto it = owner->m_links_input.cbegin(); it != owner->m_links_input.cend(); ++it) {
            if (it->get() == s) {
                owner->m_links_input.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create, destroy);
}

BaseAllocator::UPtr BaseAllocator::create_OutputLink(BaseLinkContainer* owner, BaseDataLinkOut* s) {
    auto create = [owner, s]() {
        std::shared_ptr<BaseDataLinkOut> sptr(s, [](BaseDataLinkOut* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supposed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();
            l->clear_input_output();
            // l->delOutput(NULL); // conservé en commentaire comme dans l'original
        });

        owner->m_links_output.push_back(sptr);
    };

    auto destroy = [owner, s]() {
        // std::cout << "delete_OutputLink_callback" << std::endl;
        for (auto it = owner->m_links_output.cbegin(); it != owner->m_links_output.cend(); ++it) {
            if (it->get() == s) {
                owner->m_links_output.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create, destroy);
}

BaseAllocator::UPtr BaseAllocator::create_InOutputLink(BaseLinkContainer* owner, BaseDataLinkInOut* s) {
    auto create = [owner, s]() {
        std::shared_ptr<BaseDataLinkInOut> sptr(s, [](BaseDataLinkInOut* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supposed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();
            l->clear_input_output();
            // l->delOutput(NULL);
        });

        owner->m_links_inoutput.push_back(sptr);
    };

    auto destroy = [owner, s]() {
        // std::cout << "delete_InOutputLink_callback" << std::endl;
        for (auto it = owner->m_links_inoutput.cbegin(); it != owner->m_links_inoutput.cend(); ++it) {
            if (it->get() == s) {
                owner->m_links_inoutput.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create, destroy);
}

BaseAllocator::UPtr BaseAllocator::create_ListInput(BaseLinkContainer* owner, BaseDataListInput* s) {
    auto create = [owner, s]() {
        std::shared_ptr<BaseDataListInput> sptr(s, [](BaseDataListInput* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supposed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();
            l->clear_input_output();
            // l->delOutput(NULL);
        });

        owner->m_links_listinput.push_back(sptr);
    };

    auto destroy = [owner, s]() {
        // std::cout << "delete_ListInput_callback" << std::endl;
        for (auto it = owner->m_links_listinput.cbegin(); it != owner->m_links_listinput.cend(); ++it) {
            if (it->get() == s) {
                owner->m_links_listinput.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create, destroy);
}

BaseAllocator::UPtr BaseAllocator::create_DataOut(BaseLinkContainer* owner, BaseDataOut* s) {
    auto create = [owner, s]() {
        std::shared_ptr<BaseDataOut> sptr(s, [](BaseDataOut* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supposed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();
            l->clear_input_output();
        });

        owner->m_data_out.push_back(sptr);
    };

    auto destroy = [owner, s]() {
        // std::cout << "delete_DataOut_callback" << std::endl;
        for (auto it = owner->m_data_out.cbegin(); it != owner->m_data_out.cend(); ++it) {
            if (it->get() == s) {
                owner->m_data_out.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create, destroy);
}

BaseAllocator::UPtr BaseAllocator::create_Params(ParamsContainer* owner, BaseParams* s) {
    auto create = [owner, s]() {
        std::shared_ptr<BaseParams> sptr(s, [](BaseParams* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supposed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();
        });

        owner->m_setData.push_back(sptr);
    };

    auto destroy = [owner, s]() {
        // std::cout << "delete_Params_callback" << std::endl;
        for (auto it = owner->m_setData.cbegin(); it != owner->m_setData.cend(); ++it) {
            if (it->get() == s) {
                owner->m_setData.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create, destroy);
}

BaseAllocator::UPtr BaseAllocator::create_Task(TaskContainer * owner,LocalTask * s) {
    auto create = [owner, s]() {
        std::shared_ptr<LocalTask> sptr(s, [owner](LocalTask* t) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supposed to be valid
            //most of the time the pointer is a class member of this component
            // l->notify_delete_to_listeners();

            t->setExecId(owner->m_tasks.size());
        });

        owner->m_tasks.push_back(sptr);
    };

    auto destroy = [owner, s]() {
        // std::cout << "delete_Params_callback" << std::endl;
        for (auto it = owner->m_tasks.cbegin(); it != owner->m_tasks.cend(); ++it) {
            if (it->get() == s) {
                owner->m_tasks.erase(it);
                return;
            }
        }
    };

    return BaseAllocator::create(create, destroy);
}

}
