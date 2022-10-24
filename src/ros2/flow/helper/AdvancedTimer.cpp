#include <ros2/flow/helper/AdvancedTimer.h>
#include <ros2/flow/model/BaseNode.h>
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <vector>
#include <memory>
#include <unordered_map>


namespace ros2::flow::helper {

static AdvancedTimer::TimeStat s_stats;
static AdvancedTimer::TimeStat * s_curlevel = &s_stats;
static unsigned s_curstep = 0;

void AdvancedTimer::stepBegin(const std::string & name) {
    if (s_curlevel == NULL) return;
    s_curlevel = s_curlevel->beginStep(name);
}

void AdvancedTimer::stepEnd(const std::string & name) {
    if (s_curlevel == NULL) return;
    s_curlevel = s_curlevel->endStep(name);
}

void AdvancedTimer::updateStep() {
    if (s_curlevel == NULL) return;
    s_curstep++;
}

unsigned AdvancedTimer::getStep() {
    return s_curstep;
}

unsigned AdvancedTimer::getEll() {
    return s_stats.m_ellTotal;
}

bool AdvancedTimer::isActivated() {
    return s_curlevel != NULL;
}

void AdvancedTimer::activate() {
    clear();
}

void AdvancedTimer::deActivate() {
    s_curlevel = NULL;
}

const AdvancedTimer::TimeStat & AdvancedTimer::getStat() {
    return s_stats;
}

void AdvancedTimer::clear() {
    s_stats.clear();
    s_curlevel = &s_stats;
    s_curstep = 0;
}

}
