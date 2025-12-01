#pragma once

#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include <list>
#include <variant>

#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataOut.h>

namespace assist::core {

//This task policy will execute as soon as all required connection are
class TaskRequirement_Connected  {
public:

    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataLinkOut*, BaseDataListInput*>;

    class Policy : public virtual BaseTaskRequirement {
    public:

        Policy() {
            m_trampoline_connection = make_trampoline<&Policy::on_connection>();
            m_trampoline_disconnection = make_trampoline<&Policy::on_disconnection>();
        }

        template<typename... U>
        Policy(U&&... u)
        : Policy() {
            addRequirementsConnected(std::list<LinkVariant>{ std::forward<U>(u)... });
        }

        void install() override {
            std::cout << "INSTALL REQUIREMENT" << std::endl;
        }

        void addRequirementsConnected(const std::list<LinkVariant> & links) {
            if (getTask()) {
                for (const auto& v : links) {
                    std::visit([this](auto* link) { addLink(link); }, v);
                }
                getTask()->updateValidity();
            } else {
                for (const auto& v : links) {
                    m_to_install.push_back(v);
                }
            }
        }

        virtual ~Policy() {
            uninstall_requirements_t(m_links_in);
            uninstall_requirements_t(m_links_out);
            uninstall_requirements_t(m_links_list);
        }

        void uninstall_requirements() {
            uninstall_requirements_t(m_links_in);
            uninstall_requirements_t(m_links_out);
            uninstall_requirements_t(m_links_list);
            getTask()->updateValidity();
        }

        void delLink(BaseDataLinkIn* link) { delLink_t<true>(link,m_links_in); }
        void delLink(BaseDataLinkOut* link) { delLink_t<true>(link,m_links_out); }
        void delLink(BaseDataListInput* link) { delLink_t<true>(link,m_links_list); }

        void addLink(BaseDataLinkIn* link) { addLink_t(link,m_links_in);  }
        void addLink(BaseDataLinkOut* link) { addLink_t(link,m_links_out);  }
        void addLink(BaseDataListInput* link) { addLink_t(link,m_links_list);  }

        bool canExecute() override {
            // if (m_to_install.size()) {
            //     for (const auto& v : m_to_install) {
            //         std::visit([this](auto* link) { addLink(link); }, v);
            //     }
            //     m_to_install.clear();
            // }

            for (auto it = m_links_in.cbegin();it!=m_links_in.cend();it++) {
                if ((*it)->getLinked()==NULL) return false;
            }
            for (auto it = m_links_out.cbegin();it!=m_links_out.cend();it++) {
                if ((*it)->getLinked()==NULL) return false;
            }
            for (auto it = m_links_list.cbegin();it!=m_links_list.cend();it++) {
                if (! (*it)->isConnected()) return false;
            }
            return true;
        }

        std::string toString() const override {
            std::string res = "[";
            for (auto* link : m_links_in) res += std::string(link->getName()) + " ";
            for (auto* link : m_links_out) res += std::string(link->getName()) + " ";
            for (auto* link : m_links_list) res += std::string(link->getName()) + " ";
            res += "]";
            return res;
        }

        const std::type_info& typeInfo() const override { return typeid(TaskRequirement_Connected); }

    private:
        std::list<LinkVariant> m_to_install;

        std::set<BaseDataLinkIn*> m_links_in;
        std::set<BaseDataLinkOut*> m_links_out;
        std::set<BaseDataListInput*> m_links_list;
        void (*m_trampoline_connection)(void*, core::TaskEvent_Connection*);
        void (*m_trampoline_disconnection)(void*, core::TaskEvent_Disconnection*);

        inline bool isRequired(BaseConnectable * c) {
            if (auto link = dynamic_cast<BaseDataLinkIn*>(c)) { return m_links_in.find(link) != m_links_in.cend(); }
            else if (auto link = dynamic_cast<BaseDataLinkOut*>(c)) { return m_links_out.find(link) != m_links_out.cend(); }
            else if (auto link = dynamic_cast<BaseDataListInput*>(c)) { return m_links_list.find(link) != m_links_list.cend(); }
            return false;
        }

        template<class T>
        inline void uninstall_requirements_t(std::set<T*> & list) {
            for (auto it=list.cbegin();it!=list.cend();it++) {
                (*it)->signal_connection.del_requirement_on_event(m_trampoline_connection);
                (*it)->signal_disconnection.del_requirement_on_event(m_trampoline_disconnection);
                (*it)->allocator()->del_delete_callback(this);
            }
        }

        template<bool check,class T>
        inline void delLink_t(T* link, std::set<T*> & list) {
            link->signal_connection.del_requirement_on_event(m_trampoline_connection);
            link->signal_disconnection.del_requirement_on_event(m_trampoline_disconnection);
            link->allocator()->del_delete_callback(this);
            list.erase(link);
            if (check) getTask()->updateValidity();
        }

        void delLink_on_delete(BaseDataLinkIn* link) { delLink_t<false>(link,m_links_in); }
        void delLink_on_delete(BaseDataLinkOut* link) { delLink_t<false>(link,m_links_out); }
        void delLink_on_delete(BaseDataListInput* link) { delLink_t<false>(link,m_links_list); }


        template<class T>
        inline void addLink_t(T* link, std::set<T*> & list) {
            auto it = list.find(link);
            if (it != list.cend()) return; // the link is already there

            list.insert(link);
            link->signal_connection.add_requirement_on_event(this,m_trampoline_connection,this);
            link->signal_disconnection.add_requirement_on_event(this,m_trampoline_disconnection,this);
            link->allocator()->add_delete_callback(this,[this,link](){ delLink_on_delete(link); });
            if (! link->isConnected()) getTask()->updateValidity();
        }

        void on_connection(TaskEvent_Connection * ev) {
            if (isRequired(ev->getSrc())) getTask()->updateValidity();
            if (isRequired(ev->getDst())) getTask()->updateValidity();
        }

        void on_disconnection(TaskEvent_Disconnection * ev) {
            if (isRequired(ev->getSrc())) getTask()->updateValidity();
            if (isRequired(ev->getDst())) getTask()->updateValidity();
        }

        void setTask(core::BaseLocalTask * t) {
            m_task = t;
            addRequirementsConnected(m_to_install);
            m_to_install.clear();
            getTask()->updateValidity();
        }

    };

    TaskRequirement_Connected() {}

    TaskRequirement_Connected(const std::list<LinkVariant> & links) {
        m_policy.addRequirementsConnected(links);
    }

    template<typename ...Args_t>
    TaskRequirement_Connected(Args_t... args) {
        m_policy.addRequirementsConnected({args...});
    }

    inline void addRequirementsConnected(const std::list<LinkVariant> & links) {
        m_policy.addRequirementsConnected(links);
    }

    Policy * getPolicy() { return &m_policy; }

private:
    Policy m_policy;

};

//This task policy will execute as soon as all required connection are
// ---------------------------------------------------------------------------
// TaskRequirement_DataValid
// ---------------------------------------------------------------------------
// Vérifie la validité des données pointées par des liens ou des sources locales.
// - pour BaseDataLinkIn* : le link doit être connecté (getLinked()!=NULL) et la
//   cible doit émettre DataValidation/DataInvalidation et être "isValid()".
// - pour BaseDataLinkInOut*, BaseDataOut* : vérifie isValid() sur l'objet local.
// - pour BaseParams* : vérifie isValid() sur les params.
// ---------------------------------------------------------------------------

class TaskRequirement_DataValid  {
public:
    // accepter la même forme que TaskRequirement_Connected
    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataLinkInOut*, BaseDataOut*/*, BaseParams**/>;

    class Policy : public virtual BaseTaskRequirement {
    public:

        Policy() {
            m_trampoline_validation = make_trampoline<&Policy::on_data_validation>();
            m_trampoline_invalidation = make_trampoline<&Policy::on_data_invalidation>();
            m_trampoline_connection = make_trampoline<&Policy::on_connection>();
            m_trampoline_disconnection = make_trampoline<&Policy::on_disconnection>();
        }

        virtual ~Policy() {
            // désinscription propre
            uninstall_requirements_t(m_inputs_data_link_in);
            uninstall_requirements_t(m_inputs_data_link_inout);
            uninstall_requirements_t(m_inputs_data_out);
            // for (auto &p : m_inputs_params) {
            //     uninstall_requirements_params(p.first, p.second);
            // }
        }

        // Add many via variant list (comme Connected)
        void addRequirementsDataValid(const std::list<LinkVariant> & links) {
            for (const auto & v : links) {
                std::visit([this](auto* link){ addLink(link); }, v);
            }
        }

        // Surcharge addLink par type (API publique identique au style Connected)
        void addLink(BaseDataLinkIn* link) {
            addLink_t(link, m_inputs_data_link_in);
            // si déjà connecté -> installer la surveillance des signals de la cible
            if (link->getLinked() != NULL) install_data_signals_on(link->getLinked());
        }

        void addLink(BaseDataLinkInOut* link) {
            addLink_t(link, m_inputs_data_link_inout);
            // link local : installer directement les signaux locaux (DataValidation/DataInvalidation)
            install_data_signals_on(link);
        }

        void addLink(BaseDataOut* link) {
            addLink_t(link, m_inputs_data_out);
            install_data_signals_on(link);
        }

        // void addLink(BaseParams* params) {
        //     // store index 0 by default (comme TaskInput_OnModification)
        //     if (m_inputs_params.find(params) != m_inputs_params.cend()) return;
        //     m_inputs_params[params] = 0;
        //     // signaux connection/disconnection (si pertinents)
        //     params->allocator()->add_delete_callback(this, [this, params]() { delLink(params); });
        //     // installer signaux locaux
        //     install_data_signals_on(params);
        //     updateValidity();
        // }

        // remove helpers (surcharge)
        void delLink(BaseDataLinkIn* link)  { delLink_t(link, m_inputs_data_link_in); }
        void delLink(BaseDataLinkInOut* link){ delLink_t(link, m_inputs_data_link_inout); }
        void delLink(BaseDataOut* link)     { delLink_t(link, m_inputs_data_out); }
        // void delLink(BaseParams* params)    {
        //     auto it = m_inputs_params.find(params);
        //     if (it == m_inputs_params.end()) return;
        //     // cleanup callbacks and signals
        //     params->allocator()->del_delete_callback(this);
        //     uninstall_data_signals_on(params);
        //     m_inputs_params.erase(it);
        //     updateValidity();
        // }

        void uninstall_requirements() {
            uninstall_requirements_t(m_inputs_data_link_in);
            uninstall_requirements_t(m_inputs_data_link_inout);
            uninstall_requirements_t(m_inputs_data_out);
            getTask()->updateValidity();
        }

        // -----------------------------------------------------------------------
        // Event callbacks (called by the framework)
        // -----------------------------------------------------------------------

        void on_connection(TaskEvent_Connection * ev) {
            // Si un BaseDataLinkIn de nos listes est impliqué, installer signaux sur la cible
            if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getSrc())) {
                if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                    install_data_signals_on(ev->getDst());
                }
            }
            if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getDst())) {
                if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                    install_data_signals_on(ev->getSrc());
                }
            }
            getTask()->updateValidity();
        }

        void on_disconnection(TaskEvent_Disconnection * ev) {
            // Si un BaseDataLinkIn de nos listes est impliqué, désinstaller signaux de la cible
            if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getSrc())) {
                if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                    uninstall_data_signals_on(ev->getDst());
                }
            }
            if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getDst())) {
                if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                    uninstall_data_signals_on(ev->getSrc());
                }
            }
            getTask()->updateValidity();
        }

        // validation/invalidation reçues -> re-évaluer
        void on_data_validation(TaskEvent_DataValidation * /*ev*/) {
            getTask()->updateValidity();
        }

        void on_data_invalidation(TaskEvent_DataInvalidation * /*ev*/) {
            getTask()->updateValidity();
        }

        // -----------------------------------------------------------------------
        // Can execute : stricte selon ton cahier des charges
        // -----------------------------------------------------------------------
        bool canExecute() override {
            // 1) DataLinkIn : doit être connecté ET la cible (remote) doit être valide
            for (auto* link : m_inputs_data_link_in) {
                if (!link) continue;
                if (link->getLinked() == NULL) return false;

                // obtenir la cible (type concret inconnu ici) et vérifier la validité
                auto target = link->getLinked();
                // on suppose que la cible expose isValid()
                if (!target) return false;
                if (! target->isValid()) return false;
            }

            // 2) DataLinkInOut : objets locaux doivent être valides
            for (auto* link : m_inputs_data_link_inout) {
                if (!link) continue;
                if (! link->isValid()) return false;
            }

            // 3) DataOut : locaux, doivent être valides
            for (auto* out : m_inputs_data_out) {
                if (!out) continue;
                if (! out->isValid()) return false;
            }

            // // 4) Params : doivent être valides (isValid)
            // for (auto & pr : m_inputs_params) {
            //     BaseParams* p = pr.first;
            //     if (!p) continue;
            //     if (! p->isValid()) return false;
            // }

            return true;
        }

        std::string toString() const override {
            std::string res = "[";
            for (auto* link : m_inputs_data_link_in) res += std::string(link->getName()) + " ";
            for (auto* link : m_inputs_data_link_inout) res += std::string(link->getName()) + " ";
            for (auto* link : m_inputs_data_out) res += std::string(link->getName()) + " ";
            // for (auto & pr : m_inputs_params) res += std::string(pr.first->getName()) + " ";
            res += "]";
            return res;
        }

        const std::type_info& typeInfo() const override { return typeid(TaskRequirement_DataValid); }

        void install() override {
            std::cout << "INSTALL REQUIREMENT" << std::endl;
        }

    private:
        // -----------------------------------------------------------------------
        // Conteneurs spécialisés (comme tu l'as demandé)
        // -----------------------------------------------------------------------
        std::set<BaseDataLinkIn*>    m_inputs_data_link_in;
        std::set<BaseDataLinkInOut*> m_inputs_data_link_inout;
        std::set<BaseDataOut*>       m_inputs_data_out;
        // std::map<BaseParams*, size_t> m_inputs_params;
        void (*m_trampoline_validation)(void*, core::TaskEvent_DataValidation*);
        void (*m_trampoline_invalidation)(void*, core::TaskEvent_DataInvalidation*);
        void (*m_trampoline_connection)(void*, core::TaskEvent_Connection*);
        void (*m_trampoline_disconnection)(void*, core::TaskEvent_Disconnection*);

        // -----------------------------------------------------------------------
        // Helpers : add/del template sur le pattern de TaskRequirement_Connected
        // -----------------------------------------------------------------------
        template<class T>
        inline void uninstall_requirements_t(std::set<T*> & list) {
            for (auto it = list.cbegin(); it != list.cend(); ++it) {
                // se désabonner des events de connection/disconnection
                (*it)->signal_connection.del_requirement_on_event(m_trampoline_connection);
                (*it)->signal_disconnection.del_requirement_on_event(m_trampoline_disconnection);
                // supprimer callback d'allocation
                (*it)->allocator()->del_delete_callback(this);
                // si local, aussi désinstaller les signaux de data
                uninstall_data_signals_on(*it);
            }
            list.clear();
        }

        // inline void uninstall_requirements_params(BaseParams* p, size_t /*idx*/) {
        //     if (!p) return;
        //     // enlever delete callback et signaux de data
        //     p->allocator()->del_delete_callback(this);
        //     uninstall_data_signals_on(p);
        // }

        template<class T>
        inline void delLink_t(T* link, std::set<T*> & list) {
            link->signal_connection.del_requirement_on_event(m_trampoline_connection);
            link->signal_disconnection.del_requirement_on_event(m_trampoline_disconnection);
            link->allocator()->del_delete_callback(this);
            // si local type, désinstaller signaux localement
            uninstall_data_signals_on(link);
            list.erase(link);
            getTask()->updateValidity();
        }

        template<class T>
        inline void addLink_t(T* link, std::set<T*> & list) {
            auto it = list.find(link);
            if (it != list.cend()) return; // déjà
            list.insert(link);
            // écouter connections/disconnections sur ce link (pour DataLinkIn ça permet d'installer signaux sur la cible)
            link->signal_connection.add_requirement_on_event(this,m_trampoline_connection,this);
            link->signal_disconnection.add_requirement_on_event(this,m_trampoline_disconnection,this);
            // callback pour la destruction du link
            link->allocator()->add_delete_callback(this, [this,link]() { delLink(link); });
            // si local (inout/out) on installe de suite la surveillance des signaux data
            // (pour BaseDataLinkIn, on attend la connexion pour s'abonner à la cible)
            getTask()->updateValidity();
        }


        template<typename ObjT>
        inline void install_data_signals_on(ObjT* obj) {
            if (!obj) return;
            for (auto it = obj->getSignals().cbegin(); it != obj->getSignals().cend(); ++it) {
                if (auto sig = dynamic_cast<Signal<TaskEvent_DataValidation>*>(*it)) {
                    sig->add_requirement_on_event(this,m_trampoline_validation,this);
                } else if (auto sig = dynamic_cast<Signal<TaskEvent_DataInvalidation>*>(*it)) {
                    sig->add_requirement_on_event(this,m_trampoline_invalidation,this);
                }
            }
        }

        template<typename ObjT>
        inline void uninstall_data_signals_on(ObjT* obj) {
            if (!obj) return;
            for (auto it = obj->getSignals().cbegin(); it != obj->getSignals().cend(); ++it) {
                if (auto sig = dynamic_cast<Signal<TaskEvent_DataValidation>*>(*it)) {
                    sig->del_requirement_on_event(m_trampoline_validation);
                } else if (auto sig = dynamic_cast<Signal<TaskEvent_DataInvalidation>*>(*it)) {
                    sig->del_requirement_on_event(m_trampoline_invalidation);
                }
            }
        }
    };

    // Add many via variant list (comme Connected)
    inline void addRequirementsDataValid(const std::list<LinkVariant> & links) {
        m_policy.addRequirementsDataValid(links);
    }

    Policy * getPolicy() { return &m_policy; }
    
private:
    Policy m_policy;

};

}
