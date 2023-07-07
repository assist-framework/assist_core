#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/components/RTScheduler.h>
//#include <assist/core/data/DataCallback.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/type/TextFile.h>

namespace assist::core {

class TextFileToString : public assist::core::TaskNode {
public:

    core::DataLinkIn<core::TextFile> d_texfile;
    core::DataOut<std::string> d_string;

    TextFileToString()
    : d_texfile(initLink(&d_texfile,"texfile","Signal To trigger"))
    , d_string(initData(&d_string,"script","Script data")) {
        installTask("TextFileToString", std::bind(&TextFileToString::execute,this,std::placeholders::_1))
        .addRequirements<TaskRequirement_Connected>({&d_texfile})
        .addInputs<TaskInput_OnModification>({&d_texfile});
    }

    void execute(TaskEvent::SPtr) {
        d_string.beginEdit() = d_texfile.getValue().getText();
        d_string.endEdit();
	}

};

}



