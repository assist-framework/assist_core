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




    inline typename BaseDataLink::InitLink initLink(BaseDataLink * l, const char * name, const char * help) {
        auto init = typename BaseDataLink::InitLink(name,help,this);
        if (l->isInput()) registerInput(l);
        else if (l->isOutput()) registerOutput(l);
        return init;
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
