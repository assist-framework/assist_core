#pragma once

#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <time.h>
#include <chrono>

namespace ros2::flow::helper {

class AdvancedTimer {
public :

    friend class Scheduler;

    typedef std::clock_t Time_t;

    static inline std::clock_t getTime() {
        return time(0);
    }

    class TimeStat {
    public:
        TimeStat * m_parent;
        unsigned m_call;
        unsigned m_ell;
        unsigned m_ellTotal;
        std::map<std::string,TimeStat > m_map;
        AdvancedTimer::Time_t m_start;

        TimeStat()
        : m_parent(this)
        , m_call(0)
        , m_ell(0)
        , m_ellTotal(0) {}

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

        AdvancedTimer::Time_t stop() { //one more call
            AdvancedTimer::Time_t ell = getTime() - m_start;
            m_ell += ell;
            return ell;
        }

        void clear() {
            m_ellTotal = 0;
            m_call = 0;
            m_ellTotal = 0;
            for (auto it=m_map.begin();it!=m_map.end();it++) {
                it->second.clear();
            }
        }

        /*
        struct PrintNum {
            PrintNum(double d) : val(d) {}

            inline friend std::ostream & operator << (std::ostream & str, PrintNum & p) {
                str.precision(2);
                if (p.val>0) str << " ";
                else {
                    str << "-";
                    p.val = -p.val;
                }

                for (unsigned i=10000;i>p.val && i>1;i/=10) str << " ";
                str << std::fixed << p.val << "\t";
                return str;
            }

            double val;
        };

        void print(unsigned level,double log, const double total) {
            for (std::map<std::string,TimeStat >::iterator it = m_map.begin();it != m_map.end();it++) {
                //double pcent = it->second.m_ell * 100.0 / m_ellTotal;
                PrintNum call(it->second.m_call);
                PrintNum pcent(it->second.m_ell * 100.0 / total);
                PrintNum ell(it->second.m_ell / 1000000.0);
                PrintNum avr_call(it->second.m_call / (double) log);
                PrintNum avr_ell(ell.val / (double) log);
                PrintNum call_ell(ell.val / (double) it->second.m_call);

                for (unsigned i=0;i<level;i++) std::cout << "|";
                std::cout.precision(2);
                std::cout << std::fixed << level << "\t" << ((level < 5) ? "\t" : "");
                std::cout << call;
                std::cout << avr_call;
                std::cout << ell;
                std::cout << call_ell;
                std::cout << avr_ell;
                std::cout << pcent;
                for (unsigned i=0;i<level;i++) std::cout << ".";
                std::cout << it->first << std::endl;
                it->second.print(level+1,log,total);
            }
        }*/

        TimeStat * beginStep(const std::string & name){
            std::map<std::string,TimeStat>::iterator it = this->m_map.find(name);

            if (it == m_map.cend()) {
                TimeStat stat(this);
                m_map[name] = stat;
                return stat.start();
            } else return it->second.start();
        }

        TimeStat * endStep(const std::string & name) {
            if (this->m_parent == NULL) return NULL;

            std::map<std::string,TimeStat>::iterator it = m_parent->m_map.find(name);

            if (it != m_parent->m_map.cend()) {
                helper::AdvancedTimer::Time_t ell = it->second.stop();
                m_parent->m_ellTotal += ell;
                return m_parent;
            } else {
//                std::cout << "ERROR you didn't open the timer " << name << std::endl;
                return this;
            }

        }




    };

    static void stepBegin(const std::string & name);

    static void stepEnd(const std::string & name);

    static bool isActivated();

    static void activate();

    static void deActivate();

    static unsigned getStep();

    static unsigned getEll();

    static const AdvancedTimer::TimeStat & getStat();

    static void clear();

private:
    static void updateStep();

};

}
