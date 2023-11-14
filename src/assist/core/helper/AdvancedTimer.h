#pragma once

#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <time.h>
#include <chrono>
#include <memory>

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
            activated = false;
            clear();
        }

        AdvancedTimer::Time_t start_period[2];
        std::vector<Record> records[2];
        unsigned idwork;
        bool activated;

        inline void swap() {
            idwork = (idwork) ? 0 : 1;
            records[idwork].clear();
            start_period[idwork] = getTime();
        }

        inline void add(const Record & r) {
            if (!activated) return;
            records[idwork].push_back(r);
        }

        inline void clear() {
            records[0].clear();
            records[1].clear();
            start_period[0] = getTime();
            start_period[1] = getTime();
        }
    };


    static inline void stepBegin(const char * name) {
        getRecords()->add(Record(name,BEGIN));
    }

    static inline void stepEnd(const char *name) {
        getRecords()->add(Record(name,END));
    }

    static inline void valSet(const char * name, double val) {
        getRecords()->add(Record(name,val));
    }

    static inline TimerRecord * getRecords() {
        static TimerRecord * s_records = NULL;
        if (s_records == NULL) s_records = new TimerRecord();
        return s_records;
    }

};

}
