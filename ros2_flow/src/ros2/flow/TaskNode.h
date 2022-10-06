#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <ros2/flow/Params.h>
#include <ros2/flow/Links.h>

namespace ros2::flow {

class TaskNode : public Node {
private:
    std::set<BaseDataLink*> m_input;
    std::set<BaseDataLink*> m_output;

public:

    template<class T>
    class DataLinkIn : public BaseDataLink {
    public:
        DataLinkIn(const BaseDataLink::InitLink & init) : BaseDataLink(init) {
            if (TaskNode * owner = dynamic_cast<TaskNode*>(init.m_owner))
                owner->registerInput(this);
        }

        void notifyEdit() const override {
    //        this->m_owner->notifyEdit(this);
        }

        bool isInput() override { return true; }

        bool isOutput() override { return false; }
    };

    template<class T>
    class DataLinkOut : public BaseDataLink {
    public:
        DataLinkOut(const BaseDataLink::InitLink & init) : BaseDataLink(init) {
            if (TaskNode * owner = dynamic_cast<TaskNode*>(init.m_owner))
                owner->registerOutput(this);
        }

        void notifyEdit() const override {
    //        this->m_owner->notifyEdit(this);
        }

        bool isInput() override { return false; }

        bool isOutput() override { return true; }
    };


    inline typename BaseDataLink::InitLink initLink(BaseDataLink *, const char * name, const char * help) {
        return typename BaseDataLink::InitLink(name,help,this);
    }

    virtual void execute() = 0;

    const std::set<BaseDataLink*> & getInput() const { return m_input; }

    const std::set<BaseDataLink*> & getOutput() const { return m_output; }

    void notifyEdit(const BaseDataLink * ) {

    }

    void registerInput(BaseDataLink * l) { m_input.insert(l); }

    void registerOutput(BaseDataLink * l) { m_output.insert(l); }

};

}
