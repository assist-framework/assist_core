#pragma once

#include <assist/core/model/nodes/SimpleTaskNode.h>

#include <vector>
#include <cstring>

namespace assist::core {

class SignalSequencer : public SimpleTaskNode, public TaskInput_OnAnySignal
{
    std::vector<std::unique_ptr<SignalOut<int>>> m_signals;
    std::vector<const char*> m_names;

public:
    Params<uint> p_output_count;

    SignalSequencer() 
        : TaskInput_OnAnySignal("signal", "Dispatch the input signal to all outputs.")
        , p_output_count(_init(1u, "output_count", "Number of output signals, they are triggered top to bottom."))
    {
        p_output_count.add_callback(std::bind(&SignalSequencer::update_output, this));
        update_output();
    }

    ~SignalSequencer() {
        for(const char* name : m_names) {
            free((void*)name);
        }
    }

    void on_any_signal()
    {
        int i = 0;
        for(auto & signal : m_signals) {
            signal->notify(&i);
            ++i;
        }
    }

    void update_output() {
        int to_add = (int)p_output_count.getValue() - m_signals.size();
        
        if(to_add <= 0) { // will do nothing if nothing to add
            std::for_each(m_signals.end() + to_add, m_signals.end(), [&](std::unique_ptr<SignalOut<int>> & sig){
                unregisterSignalOut(sig.get());
            });
            m_signals.erase(m_signals.end() + to_add, m_signals.end());
            m_names.erase(m_names.end() + to_add, m_names.end());
        } else {
            for(int i = 0; i < to_add; ++i) {
                std::string name = "output_" + std::to_string(m_signals.size());
                m_names.emplace_back((const char*)malloc(10 * sizeof(char)));
                strcpy(const_cast<char*>(m_names.back()), name.c_str()); 

                m_signals.emplace_back(std::make_unique<SignalOut<int>>(_init(m_names.back(), "Output signal")));
                registerSignalOut(m_signals.back().get());
            }
        }
    }
};

} // namespace assist::core