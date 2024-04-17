#pragma once

#include <assist/core/components/RTScheduler.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/VectorGraph.h>

namespace assist::core {

class FrequencySignal : public core::TaskNode {
public:

    SignalIn<RTEvent> d_signal;
    Params<VectorGraph<double> > d_frequency;

    FrequencySignal()
    : d_signal(initLink(&d_signal, "signal", "link to scheduling data"))
    , d_frequency(initData(&d_frequency, "frequency","Max Iterations")) {
        installTask("update_frequency",std::bind(&FrequencySignal::update_frequency,this,std::placeholders::_1))
        .addInputs(core::TaskInput_OnAnyEvent::create({&d_signal}));
    }

    void update_frequency(core::TaskEvent*) {
        auto now = std::chrono::high_resolution_clock::now();
        double ellapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - m_time).count() / 1000.0;
        d_frequency.beginEdit().insert(ellapsed);
        d_frequency.endEdit();
        m_time = now;
    }

private:
    std::chrono::time_point<std::chrono::high_resolution_clock> m_time;
};


}
