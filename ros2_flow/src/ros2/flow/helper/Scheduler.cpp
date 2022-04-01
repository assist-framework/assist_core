#include <ros2/flow/helper/Scheduler.h>

namespace ros2::flow::helper {

static std::vector<std::function<void()>> s_callbacks;
static std::vector<std::function<void()>> s_cleanup;
static int s_argc = 0;
static const char ** s_argv = NULL;

void Scheduler::addCallback(std::function<void()> c) {
    s_callbacks.push_back(c);
}

void Scheduler::process_event() {
    for (unsigned i=0;i<s_callbacks.size();i++) s_callbacks[i]();
}

void Scheduler::cleanup() {
    for (unsigned i=0;i<s_cleanup.size();i++) s_cleanup[i]();
}


void Scheduler::addCleanup(std::function<void()> c) {
    s_cleanup.push_back(c);
}

int & Scheduler::argc() { return s_argc; }

const char **Scheduler::argv() { return s_argv; }


}
