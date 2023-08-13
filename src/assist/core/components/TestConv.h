#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {

class TestConv : public TaskNode {
public:

    DataLinkIn<std::string> d_in;
    DataOut<int> d_out;

    TestConv()
    : d_in(initLink(&d_in,"in","pin conversion in"))
    , d_out(initData(&d_out,"out","pin conversion out")) {

        installTask("print", [this](TaskEvent*){
            std::cout << "IN Changed " << d_in.getValue() << std::endl;
        })
        .addInputs(TaskInput_OnModification::create({&d_in}));
    }


};

}
