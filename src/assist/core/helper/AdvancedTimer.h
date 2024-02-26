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
        BEGIN,
        END,
        VALSET
    };

    struct Record {
        Record() {}

        Record(const char * l,RecordType t) : start(getTime()), label(l), type(t) {}
        Record(const char * l,double d) : start(getTime()), label(l), type(VALSET), data(d) {}
        AdvancedTimer::Time_t start;
        const char * label;
        RecordType type;
        double data;
    };

    struct TimerRecord {
        TimerRecord() {
            idwork = 0;
            clear();
        }

        AdvancedTimer::Time_t start_period[2];
        std::vector<Record> records[2];
        unsigned idwork;

        inline void swap() {
            idwork = (idwork) ? 0 : 1;
            records[idwork].clear();
            start_period[idwork] = getTime();
        }

        inline void add(const Record & r) {
            records[idwork].push_back(r);
        }

        inline void clear() {
            records[0].clear();
            records[1].clear();
            start_period[0] = getTime();
            start_period[1] = getTime();
        }
    };

    static inline void setActivated(bool b) {
        *getActivated() = b;
    }

    static inline bool isActivated() {
        return *getActivated();
    }

    static inline void stepBegin(const char * name) {
        if (!*getActivated()) return;
        getRecords(std::this_thread::get_id()).add(Record(name,BEGIN));
    }

    static inline void stepEnd(const char *name) {
        if (!*getActivated()) return;
        getRecords(std::this_thread::get_id()).add(Record(name,END));
    }

    static inline void valSet(const char * name, double val) {
        if (!*getActivated()) return;
        getRecords(std::this_thread::get_id()).add(Record(name,val));
    }

    static inline const std::map<std::thread::id,TimerRecord> & getRecordsMap() { return *getInternalRecordsMap(); }

    static inline TimerRecord & getRecords(const std::thread::id & id) {
        return (*getInternalRecordsMap())[id];
    }

private:
    static bool * getActivated() {
        static bool * s_activate = NULL;
        if (s_activate == NULL) s_activate = new bool(false);
        return s_activate;
    }

    static std::map<std::thread::id,TimerRecord> * getInternalRecordsMap() {
        static std::map<std::thread::id,TimerRecord> * s_records = NULL;
        if (s_records == NULL) s_records = new std::map<std::thread::id,TimerRecord>();
        return s_records;
    }

};

}
