#pragma once

#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <time.h>
#include <chrono>

#include <assist/core/model/Base.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/helper/Scheduler.h>

namespace assist::core::helper {


/****************************************/
/*******************INFO*****************/
/****************************************/
/* To visualize the log output of the
 * timer correctly in every terminal, add
 * '[[ $- == *i* ]] && tabs -4' in your
 * bashrc before use (it set the tab
 * character to be of 4 char width) */
/****************************************/

class AdvancedTimer {
public :

    friend class Scheduler;

    typedef std::chrono::high_resolution_clock::time_point Time_t;

    static inline Time_t getTime() {
        return std::chrono::high_resolution_clock::now();
    }

    class TimeStat {
    public:

        typedef struct {
            float start;
            float end;
            inline float ell() const { return end-start; }
        } Start_End;

        TimeStat()
        : m_parent(this)
//        , m_call(0)
//        , m_ell(0)
//        , m_ellTotal(0)
        {}

        TimeStat(TimeStat * parent)
        : m_parent(parent)
//        , m_call(0)
//        , m_ell(0)
//        , m_ellTotal(0)
        {}

        TimeStat * start() {
            m_start = getTime();
//            m_call++;
            return this;
        }

        void stop() { //one more call
            long ell = std::chrono::duration_cast<std::chrono::microseconds>(getTime() - m_start).count();

//            m_ell += ell;
//			m_ellTotal += ell;

            Start_End data;
            data.start = std::chrono::duration_cast<std::chrono::microseconds>(m_start - AdvancedTimer::getStat().m_start).count();
            data.end = data.start+ell;
            data.start*=1.0/1000.0;
            data.end*=1.0/1000.0;
            m_start_end.push_back(data);
            m_ell_total += data.end-data.start;
            m_max = std::max(data.end-data.start,m_max);
//            return ell;
        }

        void clear() {
//            m_ell = 0;
//            m_call = 0;
//            m_ellTotal = 0;
            m_start_end.clear();
            m_ell_total = 0.0;
            m_max = 0.0;

            for (auto it=m_map.begin();it!=m_map.end();it++) {
                it->second->clear();
            }
        }

		TimeStat& operator=(const TimeStat& input)
		{
			m_map = input.m_map;
            m_parent = input.m_parent;
			m_start = input.m_start;
            m_start_end = input.m_start_end;
            m_ell_total = input.m_ell_total;
            m_max = input.m_max;
//            m_time_since_start  = input.m_time_since_start;
			return *this;
		}

		void printHeader(unsigned maxLevel,int additionalTabs) const;

		void print(unsigned level, double total,unsigned maxLevel, double& elapsed, int additionalTabs) const;

		unsigned getMaxLevel(unsigned level) const;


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
                it->second->stop();
                return m_parent;
            } else {
                std::cout << "ERROR you didn't open the timer " << name << std::endl;
                return this;
            }

        }

        float ellTotal() const {
            if (m_parent==this)
                return m_time_since_start;

//            double ellTotal = 0.0;
//            for (unsigned i=0;i<m_start_end.size();i++) {
//                ellTotal+=m_start_end[i].end-m_start_end[i].start;
//            }
//            return ellTotal;
            return m_ell_total;
        }

        float max() const {
            return m_max;
        }


        typedef std::shared_ptr<TimeStat> SPtr;

		TimeStat * m_parent;
        std::map<std::string,TimeStat::SPtr > m_map;
        AdvancedTimer::Time_t m_start;
        float m_time_since_start; //only updated in the root
        double m_ell_total;
        float m_max;
        std::vector<Start_End> m_start_end;
    };



    class ValStat {
    public:

        ValStat()
        : m_num(0), m_numIt(0), m_min(0), m_max(0), m_vtotal(0), m_vtotal2(0), m_vtotalIt(0)
        {}



        void clear() {
            m_num = 0.0;
            m_min = 0.0;
            m_max = 0.0;
            m_numIt = 0.0;
            m_vtotal = 0.0;
            m_vtotal2 = 0.0;
            m_vtotalIt = 0.0;
        }

        ValStat& operator=(const ValStat& input)
        {
            m_min = input.m_min;
            m_max = input.m_max;
            m_vtotalIt = input.m_vtotalIt;
            m_vtotal = input.m_vtotal;
            m_vtotal2 = input.m_vtotal2;
            m_num = input.m_num;
            m_numIt = input.m_numIt;

            return *this;
        }

        ValStat * processSetVal(double val)
        {
            std::cout << "inside processSetVal" << std::endl;
            if (m_num == 1 || m_vtotalIt < m_min) m_min = m_vtotalIt;
            if (m_num == 1 || m_vtotalIt > m_max) m_max = m_vtotalIt;

            m_vtotalIt = val;
            m_vtotal += val;
            m_vtotal2 += val*val;
            ++m_num;

            return this;
        }

        ValStat * processAddVal(double val)
        {
            std::cout << "inside processAddVal" << std::endl;
            if (m_num == 1 || m_vtotalIt < m_min) m_min = m_vtotalIt;
            if (m_num == 1 || m_vtotalIt > m_max) m_max = m_vtotalIt;

            m_vtotalIt += val;
            m_vtotal += val;
            m_vtotal2 += val*val;

            return this;
        }

        void printHeader(unsigned maxLevel,int additionalTabs) const;

        void print(unsigned level, double total,unsigned maxLevel, double& elapsed, int additionalTabs) const;


        float max() const {
            return m_max;
        }

        float min() const {
            return m_min;
        }


        typedef std::shared_ptr<ValStat> SPtr;

        double m_min, m_max, m_vtotalIt;
        double m_vtotal, m_vtotal2;
        int m_num, m_numIt;
    };



    static void stepBegin(const std::string & name);

    static void stepEnd(const std::string & name);

    static ValStat * valSet(const std::string id, double val);

    static ValStat * valAdd(const std::string id, double val);

    static bool isActivated();

//    static bool isUpdatedPrevious();

    static void setActivate(bool b);

//    static void setUpdatePrevious(bool b);

    static AdvancedTimer::TimeStat & getStat();

    static const AdvancedTimer::TimeStat & getLast();

    static std::map<std::string,AdvancedTimer::ValStat::SPtr > & getValStat();

    static const std::map<std::string,AdvancedTimer::ValStat::SPtr > & getLastValStat();

    static void setFrequencyUpdate(double f);

    static double getFrequencyUpdate();

    static unsigned getSchedulerFPS();


private:
    static void updateStep();

    static void save();

    static void clear();

};


//class TimerScheduler : public InternalDataContainer::InternalDataWithParams
//{
//public :

//	Params<int> d_ellapsed;
//	Params<bool> d_printLog;


//	TimerScheduler()
//	: d_ellapsed(initParams(&d_ellapsed, 25, "timeIntegration", "Number of ms ellapsed between updates"))
//	, d_printLog(initParams(&d_printLog, false, "printLog", "Number of ms ellapsed between updates"))
//	, m_schedulerStarted(false)
//	{

//        d_ellapsed.addCallback([&]() {
//			if(m_schedulerStarted)
//				helper::Scheduler::getSchedulingData(this).m_desiredEllapsedTime = d_ellapsed.getValue();
//		});
//    }

//	void execute();

//	void toggleScheduler()
//	{
//		if(m_schedulerStarted) stopScheduler();
//		else startScheduler();
//	}

//	void startScheduler()
//	{
//		if(!m_schedulerStarted)
//		{
//            helper::Scheduler::addScheduler(this, "TimerScheduler", [&]()
//			{ execute(); }, d_ellapsed.getValue());
//			helper::AdvancedTimer::activate();
//			m_schedulerStarted = true;
//		}
//	}

//	void stopScheduler()
//	{
//		if(m_schedulerStarted)
//		{
//			helper::Scheduler::removeScheduler(this);
//			helper::AdvancedTimer::deActivate();
//			m_schedulerStarted = false;
//		}

//	}
//private:
//	bool m_schedulerStarted;
//};

}
