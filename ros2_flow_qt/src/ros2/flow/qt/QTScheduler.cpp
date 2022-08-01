#include <ros2/flow/qt/QTScheduler.h>
#include <QApplication>
#include <thread>
#include <signal.h>
#include <QProcess>
#include <ucontext.h>
#include <setjmp.h>
#include <ros2/flow/helper/BackTrace.cpp>
#include <ros2/flow/helper/Scheduler.h>

namespace ros2::flow::qt {

static volatile QApplication * s_app = NULL;
static volatile bool s_running = false;
static sigjmp_buf safe_mark;
static std::vector<std::function<void()>> s_functions;
static std::thread * s_QtThread;
static std::thread::id s_QtThreadId;
static std::mutex g_update_mutex;
std::atomic<int> s_lock,s_exec;

void sighandler(int signum) {
    if (std::this_thread::get_id() == s_QtThread->get_id()) {
        //jump to safe zone in qt thread
        std::cerr << std::endl << "########## SIG " << signum << " - " << ros2::flow::helper::BackTrace::SigDescription(signum) << " ##########" << std::endl;
        ros2::flow::helper::BackTrace::dump();

        //tell the signal is handeled
        sigset_t ss;
        sigemptyset(&ss);
        sigaddset(&ss, signum);
        sigprocmask(SIG_UNBLOCK, &ss, NULL);

        siglongjmp(safe_mark, -1);
        return;
    }

    ros2::flow::helper::BackTrace::sig(signum);
}

static inline void create_qApp() {
    char *myargv [1];
    int myargc=1;
    myargv [0]=strdup ("ros2_qt");
    s_app = new QApplication(myargc,myargv);
}

static inline void destroy_qApp() {
    if (s_app!=NULL) {
        s_app->closeAllWindows();
        s_app->quit();
        delete s_app;
        s_app = NULL;
    }
}

void QtScheduler::lock() {
    if (std::this_thread::get_id() == s_QtThreadId) return;

    s_lock=1;
    g_update_mutex.lock();
}

void QtScheduler::unlock() {
    if (std::this_thread::get_id() == s_QtThreadId) return;

    g_update_mutex.unlock();
    s_lock=0;
}


void QtScheduler::qt_start() {
    if (s_app != NULL) return;

    s_running = false;

    s_QtThread = new std::thread([=]() {
        s_QtThreadId = std::this_thread::get_id();
//        std::cout << "QT THREAD = " << std::this_thread::get_id() << std::endl;

        if (sigsetjmp(safe_mark, 0) == -1) {
            std::cerr << "Trying to restart qt thread... good luck !" << std::endl;
            destroy_qApp();
        }

        create_qApp();
        s_running = true;
        while (s_running) {
            if (s_lock>0) continue;
            g_update_mutex.lock();

            s_app->processEvents();
//            s_app->sendPostedEvents();
//            QCoreApplication::processEvents();

//            if (s_functions.empty()) continue;

            //we copy functions since calling this function may add new functions in the scheduler
            std::vector<std::function<void()>> functions_copy = s_functions;
            s_functions.clear();

            //execute user function
            for (unsigned i=0;i<functions_copy.size();i++) functions_copy[i]();

            s_exec=0;

            g_update_mutex.unlock();
        }

        destroy_qApp();
    });
    s_QtThread->detach();

//    s_QtThread->detach();
    while (!s_running) usleep(10);// wait for qt thread creation

    signal(SIGSEGV, sighandler);
}

void QtScheduler::qt_execute_async(std::function<void()> f) {
    if (s_app==NULL) qt_start();


    lock();
        s_functions.push_back(f);
    unlock();
}

void QtScheduler::qt_execute_sync(std::function<void()> f) {
    if (s_app==NULL) qt_start();

    if (std::this_thread::get_id() == s_QtThreadId) f();
    else {
        lock();
            s_exec = 1;
            s_functions.push_back(f);
        unlock();

        while (s_exec) {
            usleep(1);
        }
    }
}

void QtScheduler::qt_stop() {
    s_running = false;
    while (s_app!=NULL) usleep(10);// wait for qapp deletion

//    if (s_QtThread) {
//        delete s_QtThread;
//        s_QtThread = NULL;
//    }
}

//void QtScheduler::synchronize() {
//    while (! s_functions.empty()) usleep(10);
//}


}
