#pragma once

#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <time.h>
#include <chrono>
#include <memory>
#include <thread>

#include <assist/core/helper/Scheduler.h>

namespace assist::core::helper {

class AdvancedTimer {
public :

    typedef std::chrono::high_resolution_clock::time_point Time_t;

    static inline Time_t getTime() {
        return std::chrono::high_resolution_clock::now();
    }

    enum RecordType {
        TIMER,
        VALSET
    };

    struct Record {
        AdvancedTimer::Time_t start_time;
        AdvancedTimer::Time_t end_time;
        double data;
        const char * label;
        unsigned level;
        RecordType type;
        bool valid;
    };

    struct RecordRef {
        unsigned id;
        RecordRef() : id(std::numeric_limits<unsigned>::max()) {}
        RecordRef(unsigned i) : id(i) {}
    };

    class TimerRecord {
        friend class AdvancedTimer;
    public:
        TimerRecord() {
            activated = false;
            idwork = 0;
            clear();
            std::stringstream ss;
            ss << std::this_thread::get_id();
            name = ss.str();
        }

        inline void swap() const {
//            unsigned id_w = getIdWork();
            unsigned id_nw = getNotIdWork();

            //Warning modification of data
            //If it's a multithread we need to swap only when data are clear
//            end_period[id_w] = getTime();
            records[id_nw].clear();
            start_period[id_nw] = getTime();
//            end_period[id_nw] = start_period[id_nw];
            level[id_nw] = 0;

            //Swapping indexes
            idwork = id_nw;
        }

        inline bool isActivated() const { return activated;}

        inline void activate() const { activated = true;}

        inline void desactivate() const { activated = false;}

        inline unsigned getIdWork() const { return idwork; }

        inline unsigned getNotIdWork() const { return (idwork) ? 0 : 1; }

        inline const std::vector<Record> & getRecords(unsigned id) const { return records[id]; }

        inline std::vector<Record> & getRecords(unsigned id) { return records[id]; }

        inline const AdvancedTimer::Time_t & getStartPeriod(unsigned id) const { return start_period[id]; }

//        inline const AdvancedTimer::Time_t & getEndPeriod(unsigned id) const { return end_period[id]; }

        const std::string & getName() const { return name; }

        void setName(const char * n) const { name = n; }

    private:
        inline RecordRef add_time(const char * name) {
            unsigned res = records[idwork].size();

            records[idwork].resize(records[idwork].size()+1);
            records[idwork][res].label = name;
            records[idwork][res].level = level[idwork];
            records[idwork][res].type = TIMER;
            records[idwork][res].valid = false;
            records[idwork][res].start_time = getTime();
            records[idwork][res].end_time = records[idwork][res].start_time;
            level[idwork]++;

            return RecordRef(res);
        }

        inline void end_time(const RecordRef & ref) {
            if (ref.id>records[idwork].size()) return;

            Record & r = records[idwork][ref.id];
            if (! r.valid) {
                level[idwork]--;
                r.valid = true;
                r.end_time = getTime();
            }
        }

        inline void add_val(const char * name,double v) {
            unsigned res = records[idwork].size();
            records[idwork].resize(records[idwork].size()+1);
            records[idwork][res].label = name;
            records[idwork][res].level = level[idwork];
            records[idwork][res].type = VALSET;
            records[idwork][res].valid = true;
            records[idwork][res].start_time = getTime();
            records[idwork][res].end_time = records[idwork][res].start_time;
            records[idwork][res].data = v;
        }

        inline void clear() const {
            records[0].clear();
            records[1].clear();
            start_period[0] = getTime();
            start_period[1] = getTime();
//            end_period[0] = start_period[0];
//            end_period[1] = start_period[1];
            level[0] = 0;
            level[1] = 0;
        }

        mutable AdvancedTimer::Time_t start_period[2];
//        mutable AdvancedTimer::Time_t end_period[2];
        mutable std::vector<Record> records[2];
        mutable int level[2];
        mutable unsigned idwork;
        mutable bool activated;
        mutable std::string name;
    };

    static inline bool isActivatedTimer() { return *activated(); }

    static inline void activateTimer() { *activated() = true;  }

    static inline void desactivateTimer() { *activated() = false; }



    static inline RecordRef stepBegin(const char * name) {
        if (! activated()) return RecordRef();
        TimerRecord & records = getRecords(std::this_thread::get_id());
        if (records.isActivated()) return records.add_time(name);
        else return RecordRef();
    }

    static inline void stepEnd(RecordRef & ref) {
        if (! activated()) return;
        TimerRecord & records = getRecords(std::this_thread::get_id());
        if (records.isActivated()) records.end_time(ref);
    }

    static inline void valSet(const char * name, double val) {
        if (! activated()) return;
        TimerRecord & records = getRecords(std::this_thread::get_id());
        if (records.isActivated()) records.add_val(name,val);
    }

    static inline const std::map<std::thread::id,TimerRecord> & getRecordsMap() {
        return *getInternalRecordsMap();
    }

    static inline TimerRecord & getRecords(const std::thread::id & id) {
        return (*getInternalRecordsMap())[id];
    }

private:
    static bool * activated() {
        static bool * activated = NULL;
        if (activated==NULL) activated = new bool(false);
        return activated;
    }

    static std::map<std::thread::id,TimerRecord> * getInternalRecordsMap() {
        static std::map<std::thread::id,TimerRecord> * s_records = NULL;
        if (s_records == NULL) s_records = new std::map<std::thread::id,TimerRecord>();
        return s_records;
    }
};

}
