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
static std::mutex g_update_mutex;
std::atomic<int> s_lock;

//class QTSchedulingObject : public helper::Scheduler::SchedulingObject {
//public:
//    void cleanup() {
//        std::cout << "STOP QT" << std::endl;
//        QtScheduler::qt_stop();
//    }

//    void update(double ) {}
//};

//static QTSchedulingObject * s_cleanUP;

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

void QtScheduler::qt_start() {
    if (s_app != NULL) return;

    signal(SIGSEGV, sighandler);

    g_update_mutex.lock();

    s_QtThread = new std::thread([]() {
        char *myargv [1];
        int myargc=1;
        myargv [0]=strdup ("ros2_qt");

        if (sigsetjmp(safe_mark, 0) == -1) {
            std::cerr << "Trying to restart qt thread... good luck !" << std::endl;

            delete s_app;
            s_app = new QApplication(myargc,myargv);

        } else {

            s_app = new QApplication(myargc,myargv);
            g_update_mutex.unlock();

        }

        s_running = true;
        while (s_running) {
            s_app->processEvents();
            s_app->sendPostedEvents();
//            QCoreApplication::processEvents();

            if (s_functions.empty()) continue;
            if (s_lock == 1) continue;

            g_update_mutex.lock();

            //execute user function
            for (unsigned i=0;i<s_functions.size();i++) s_functions[i]();
            s_functions.clear();

            g_update_mutex.unlock();
        }

//        s_app->exec();

        s_app->closeAllWindows();
        s_app->quit();
//        s_app->exit();
        delete s_app;
        s_app = NULL;
    });

    g_update_mutex.lock();
    g_update_mutex.unlock();
//    s_cleanUP = new QTSchedulingObject();
}

void QtScheduler::qt_execute_async(std::function<void()> f) {
    if (s_app==NULL) qt_start();

    if (std::this_thread::get_id() == s_QtThread->get_id()) {
        f();
    } else {
        s_lock = 1;
        g_update_mutex.lock();
        s_functions.push_back(f);
        g_update_mutex.unlock();
        s_lock = 0;
    }
}

void QtScheduler::qt_stop() {
    s_running = false;
    if (s_QtThread) {
        s_QtThread->join();
        delete s_QtThread;
    }
    s_QtThread = NULL;
}

void QtScheduler::synchronize() {
    while (! s_functions.empty()) usleep(10);
}


}
