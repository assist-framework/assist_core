#pragma once

#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <time.h>
#include <chrono>

#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/Params.h>
#include <ros2/flow/helper/Scheduler.h>

namespace ros2::flow::helper {

class AdvancedTimer {
public :

    friend class Scheduler;

    typedef std::chrono::high_resolution_clock::time_point Time_t;

    static inline Time_t getTime() {
        return std::chrono::high_resolution_clock::now();
    }

    class TimeStat {
    public:


        TimeStat()
        : m_parent(this)
        , m_call(0)
        , m_ell(0)
        , m_ellTotal(0)
		{
//			m_map.
		}

        TimeStat(TimeStat * parent)
        : m_parent(parent)
        , m_call(0)
        , m_ell(0)
        , m_ellTotal(0) {}

        TimeStat * start() {
            m_start = getTime();
            m_call++;
            return this;
        }

        long stop() { //one more call
            long ell = std::chrono::duration_cast<std::chrono::microseconds>(getTime() - m_start).count();
            m_ell += ell;
			m_ellTotal += ell;

			return ell;
        }

        void clear() {
            m_ell = 0;
            m_call = 0;
            m_ellTotal = 0;
            for (auto it=m_map.begin();it!=m_map.end();it++) {
                it->second->clear();
            }
        }

		TimeStat& operator=(const TimeStat& input)
		{
			m_map = input.m_map;
			m_parent = input.m_parent;
			m_ell = input.m_ell;
			m_ellTotal = input.m_ellTotal;
			m_call = input.m_call;
			m_start = input.m_start;
//			for(auto & obj : input.m_map)
//			{
//				m_map[obj.first] = obj.second;
//				m_map[obj.first].m_parent = this;
//			}
			return *this;
		}

		void printHeader() const
		{
       			 std::cout<<"Level"<<'\t'
						  <<"Nb call"<<'\t'
						  <<"Time (ms)"<<'\t'
						  <<"Chain time (ms)"<<'\t'
						  <<"Time (/call)"<<'\t'
						  <<"Percent (total)"<<'\t'
						  <<"Name"<<std::endl;
					print(0);
		}


		void print(unsigned level) const
		{
			for (std::map<std::string,TimeStat::SPtr >::const_iterator it = m_map.cbegin();it != m_map.cend();it++)
			{




				for (unsigned i=0;i<level;i++) std::cout << "|";
				std::cout.precision(2);
				std::cout << std::fixed << level << "\t" << ((level < 5) ? "\t" : "");
//				std::cout << call;
//				std::cout << avr_call;
//				std::cout << ell;
//				std::cout << call_ell;
//				std::cout << avr_ell;
//				std::cout << pcent;
//				for (unsigned i=0;i<level;i++) std::cout << ".";
				std::cout << it->first << std::endl;
				it->second->print(level+1);
			}
		}

        TimeStat * beginStep(const std::string & name){
            std::map<std::string,TimeStat::SPtr>::iterator it = this->m_map.find(name);

            if (it == m_map.cend()) {
                m_map[name] = TimeStat::SPtr(new TimeStat(this));
                return m_map[name]->start();
            } else return it->second->start();
        }

        TimeStat * endStep(const std::string & name) {
            if (this->m_parent == NULL) return NULL;

            std::map<std::string,TimeStat::SPtr>::iterator it = m_parent->m_map.find(name);

            if (it != m_parent->m_map.cend()) {
                long ell = it->second->stop();
                m_parent->m_ell -= ell;

                return m_parent;
            } else {
                std::cout << "ERROR you didn't open the timer " << name << std::endl;
                return this;
            }

        }

        typedef std::shared_ptr<TimeStat> SPtr;

		TimeStat * m_parent;
		unsigned m_call;
		long m_ell;
		long m_ellTotal;
		std::map<std::string,TimeStat::SPtr > m_map;
		AdvancedTimer::Time_t m_start;
    };

    static void stepBegin(const std::string & name);

    static void stepEnd(const std::string & name);

    static bool isActivated();

    static void activate();

    static void deActivate();

    static unsigned getStep();

    static unsigned getEll();

    static AdvancedTimer::TimeStat & getStat();

    static const AdvancedTimer::TimeStat & getLast();

    static void save();

    static void clear();

private:
    static void updateStep();

};


class TimerScheduler : public InternalDataWithParams
{
public :

	Params<int> d_ellapsed;
	Params<bool> d_printLog;


	TimerScheduler()
	: d_ellapsed(initParams(&d_ellapsed, 25, "timeIntegration", "Number of ms ellapsed between updates"))
	, d_printLog(initParams(&d_printLog, false, "printLog", "Number of ms ellapsed between updates"))
	, m_schedulerStarted(false)
	{

		d_ellapsed.addCallback([=]() {
			if(m_schedulerStarted)
				helper::Scheduler::getSchedulingData(this).m_desiredEllapsedTime = d_ellapsed.getValue();
		});
	};


	void execute()
	{
		AdvancedTimer::save();
		if(d_printLog.getValue())
		{
			AdvancedTimer::getLast().printHeader();
		}
		AdvancedTimer::clear();


	}

	void startScheduler()
	{
		if(!m_schedulerStarted)
		{
			helper::Scheduler::addScheduler(this, "TimerScheduler", [=]()
			{ execute(); }, d_ellapsed.getValue());
			helper::AdvancedTimer::activate();
			m_schedulerStarted = true;
		}
	}

	void stopScheduler()
	{
		if(m_schedulerStarted)
		{
			helper::Scheduler::removeScheduler(this);
			helper::AdvancedTimer::deActivate();
			m_schedulerStarted = false;
		}

	}
private:
	bool m_schedulerStarted;
};

}
