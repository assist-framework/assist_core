#pragma once

#include <assist/core/model/nodes/SimpleTaskNode.h>

#include <vector>
#include <cstring>

namespace assist::core {

template<typename Signal_t>
class SignalSequencerImpl : public SimpleTaskNode
{
protected:
    std::vector<std::unique_ptr<SignalOut<Signal_t>>> m_signals;
    std::vector<const char*> m_names;

public:
    Params<uint> p_output_count;

    SignalSequencerImpl() 
        : p_output_count(_init(1u, "output_count", "Number of output signals to create. Outputs are triggered in ascending order."))
    {
        p_output_count.add_callback(std::bind(&SignalSequencerImpl::update_output, this));
        update_output();
    }

    ~SignalSequencerImpl() {
        for(const char* name : m_names) {
            free((void*)name);
        }
    }

    SignalOut<Signal_t>* getSignal(int i){
        if (i >= m_signals.size())
            return nullptr;
        else
            return m_signals[i].get();
    }

    size_t getNbSignals(){
        return m_signals.size();
    }

private:
    void update_output() {
        int to_add = (int)p_output_count.getValue() - m_signals.size();
        
        if(to_add <= 0) { // will do nothing if nothing to add
            std::for_each(m_signals.end() + to_add, m_signals.end(), [&](std::unique_ptr<SignalOut<Signal_t>> & sig){
                unregisterSignalOut(sig.get());
            });
            m_signals.erase(m_signals.end() + to_add, m_signals.end());
            m_names.erase(m_names.end() + to_add, m_names.end());
        } else {
            for(int i = 0; i < to_add; ++i) {
                std::string name = "output_" + std::to_string(m_signals.size());
                m_names.emplace_back((const char*)malloc(10 * sizeof(char)));
                strcpy(const_cast<char*>(m_names.back()), name.c_str()); 

                m_signals.emplace_back(std::make_unique<SignalOut<Signal_t>>(_init(m_names.back(), "Ordered event output emitted by the sequencer.")));
                registerSignalOut(m_signals.back().get());
            }
        }
    }
};


template<typename Signal_t>
class SignalSequencer : public SignalSequencerImpl<Signal_t>, public TaskInput_OnSignal<Signal_t>
{
    using SignalSequencerImpl<Signal_t>::m_signals;
public:
    static const char* getDescription() {
        return R"(**SignalSequencer** forwards each incoming typed event to a configurable sequence of outputs.

Use `output_count` to choose how many outputs are exposed. When `signal` receives an event, the same event is emitted through `output_0`, `output_1`, and the remaining outputs in ascending order.)";
    }

    SignalSequencer() 
        : TaskInput_OnSignal<Signal_t>("signal", "Event input forwarded to each output in ascending order.")
    {}

    void on_signal(Signal_t * ev) override
    {
        for(auto & signal : m_signals)
            signal->notify(ev);
    }
};


class AnySignalSequencer : public SignalSequencerImpl<uint>, public TaskInput_OnAnySignal
{
public:
    static const char* getDescription() {
        return R"(**AnySignalSequencer** turns one incoming notification into an ordered sequence of numbered events.

Use `output_count` to choose how many outputs are exposed. When `signal` is triggered, the component emits `output_0`, `output_1`, and the remaining outputs in ascending order. Each output carries its zero-based position in the sequence.)";
    }

    AnySignalSequencer() 
        : TaskInput_OnAnySignal("signal", "Event input that triggers each numbered output in ascending order.")
    {}

    void on_any_signal() override
    {
        uint i = 0;
        for(auto & signal : m_signals) {
            signal->notify(&i);
            ++i;
        }
    }
};

} // namespace assist::core
