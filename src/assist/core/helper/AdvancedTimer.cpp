//#include <assist/core/helper/AdvancedTimer.h>
//#include <string>
//#include <stdio.h>
//#include <stdlib.h>
//#include <sstream>
//#include <vector>
//#include <memory>
//#include <unordered_map>


//namespace assist::core::helper {

//static AdvancedTimer::TimeStat s_stats[2];
//static AdvancedTimer::TimeStat * s_curlevel = &s_stats[0];
//static std::map<std::string,AdvancedTimer::ValStat::SPtr > s_ValMap[2];
//static std::map<std::string,AdvancedTimer::ValStat::SPtr > * s_curLevelVal = &s_ValMap[0];
////static unsigned s_curstep = 0;
//static int s_curStat = 0;
//static bool s_activated = false;
//static AdvancedTimer::Time_t s_scheduler_timer;
//static unsigned s_scheduler_fps = 0;
//static unsigned s_scheduler_count = 0;
////static bool s_update = false;
////static bool s_update_prev = true;
//static double s_frequency=500;
//static unsigned s_counter = 0;

//static std::vector<AdvancedTimer::Record> * s_records = NULL;

//void AdvancedTimer::setFrequencyUpdate(double f) {
//    if (f <= 0) {
//        setActivate(false);
//    } else {
//        s_frequency = f;

//        if (helper::Scheduler::hasSchedulingData(&s_activated))
//            helper::Scheduler::getSchedulingData(&s_activated)->m_desiredEllapsedTime = s_frequency;
//        else
//            setActivate(true);
//    }
//}

//double AdvancedTimer::getFrequencyUpdate() {
//    return s_frequency;
//}

//void AdvancedTimer::stepBegin(const char * name) {
//    if (!s_records) return;
//    s_records->push_back(Record(name,BEGIN));
//}

//void AdvancedTimer::stepEnd(const char *name) {
//    if (!s_records) return;
//    s_records->push_back(Record(name,END));
//}

//void AdvancedTimer::valSet(const char * name, double val) {
//    if (!s_records) return;
//    s_records->push_back(Record(name,val));

////    if (!s_activated) return NULL;
////    if (s_curLevelVal == NULL) return NULL;

////    std::map<std::string,ValStat::SPtr>::iterator it = AdvancedTimer::getValStat().find(id);

////    if (it == AdvancedTimer::getValStat().cend()) {
////        AdvancedTimer::getValStat()[id] = ValStat::SPtr(new AdvancedTimer::ValStat());
////        return AdvancedTimer::getValStat()[id]->processSetVal(val);
////    } else return it->second->processSetVal(val);
//}

////AdvancedTimer::ValStat * AdvancedTimer::valAdd(const std::string id, double val) {
////    if (!s_activated) return NULL;
////    if (s_curLevelVal == NULL) return NULL;

////    std::map<std::string,ValStat::SPtr>::iterator it = AdvancedTimer::getValStat().find(id);

////    if (it == AdvancedTimer::getValStat().cend()) {
////        AdvancedTimer::getValStat()[id] = ValStat::SPtr(new ValStat());
////        return AdvancedTimer::getValStat()[id]->processAddVal(val);
////    } else return it->second->processAddVal(val);
////}

//void AdvancedTimer::updateStep() {
//    s_scheduler_count++;

//    AdvancedTimer::Time_t current = getTime();
//    if (std::chrono::duration_cast<std::chrono::microseconds>(current - s_scheduler_timer).count() > 1000000) {
//        s_scheduler_timer = current;
//        s_scheduler_fps = s_scheduler_count;
//        s_scheduler_count = 0;
//    }

//    if (!s_activated) return;
//    if (s_curlevel == NULL) return;

//    getStat().m_time_since_start = std::chrono::duration_cast<std::chrono::microseconds>(getTime() - getStat().m_start).count() * 1.0/1000;
//}

//unsigned AdvancedTimer::getSchedulerFPS() {
//    return s_scheduler_fps;
//}

////unsigned AdvancedTimer::getStep() {
////    return s_curstep;
////}

////unsigned AdvancedTimer::getEll() {
////    return s_stats[s_curStat].m_ellTotal;
////}

//bool AdvancedTimer::isActivated() {
//    return s_activated;
//}

////bool AdvancedTimer::isUpdatedPrevious() {
////    return s_update_prev;
////}

//void AdvancedTimer::setActivate(bool b) {
//    s_activated = b;
////    if (!s_activated) b=false;
////    s_update = b;
////    s_update_prev =true;
////    if (!b) save();

//    if (s_activated) {
//        if (! helper::Scheduler::hasSchedulingData(&s_activated)) {
//            AdvancedTimer::clear();

//            helper::Scheduler::executeLater([=](){
//                helper::Scheduler::addScheduler(&s_activated, "TimerScheduler", [&]() {
//                    AdvancedTimer::save();
//                    AdvancedTimer::clear();
//                    AdvancedTimer::stepBegin("TimerScheduler");
//                }, s_frequency);
//            });
//        }
//    } else {
//        helper::Scheduler::removeScheduler(&s_activated);
//    }
//}

////void AdvancedTimer::setUpdatePrevious(bool b) {
////    s_update_prev = b;
////}


//AdvancedTimer::TimeStat & AdvancedTimer::getStat() {
//    return s_stats[s_curStat];
//}

//const AdvancedTimer::TimeStat & AdvancedTimer::getLast() {
//    return s_stats[(s_curStat +1)%2 ];
//}

//std::map<std::string,AdvancedTimer::ValStat::SPtr > & AdvancedTimer::getValStat() {
//    return s_ValMap[s_curStat];
//}

//const std::map<std::string,AdvancedTimer::ValStat::SPtr > & AdvancedTimer::getLastValStat() {
//    return s_ValMap[(s_curStat +1)%2 ];
//}

//void AdvancedTimer::TimeStat::print(unsigned /*level*/, double /*total*/, unsigned /*maxLevel*/, double& /*elapsed*/,int /*additionalTabs*/) const
//{
////	for (std::map<std::string,TimeStat::SPtr >::const_iterator it = m_map.cbegin();it != m_map.cend();it++)
////	{
////		if (it->second->m_call)
////		{
////			double ell = it->second->m_ell / 1000.0;

////			for (unsigned i=0;i<level;i++) std::cout << "|";
////			std::cout.precision(2);
////			std::cout << std::fixed << level ;
////			int additionalTabsHere = additionalTabs;
////			if(level <3) std::cout <<'\t' ;
////			if(level <7) std::cout <<'\t' ;
////			if(level >=7)
////			{
////				int nbCharLevel = (level + ((int) (log(level) / log(10) + 1) /*#digits*/));
////				additionalTabsHere = additionalTabs - ((nbCharLevel - 8) / 4) ;
////			}
////			for(int i=0; i<additionalTabsHere; ++i)
////			{
////				std::cout<<'\t';
////			}
////			std::cout << it->second->m_call<< "\t"<< "\t";
////			std::cout << ell<< "\t"<<((ell >=10000) ? "" : "\t");
////			elapsed += ell;

////			std::cout << it->second->m_ellTotal / 1000.0<< "\t\t"<<((it->second->m_ellTotal / 1000.0 >=10000) ? "" : "\t");
////			std::cout << ell / ((double) it->second->m_call)<< "\t\t\t";
////			std::cout << ell * 100.0 / total<< "\t\t\t";
////			std::cout << it->first << std::endl;
////			it->second->print(level+1,total,maxLevel,elapsed,additionalTabs);
////		}
////	}
//}


//void AdvancedTimer::TimeStat::printHeader(unsigned /*maxLevel*/,int additionalTabs) const {
//	std::cout<<"\033[30;47mLevel"<<'\t';
//    for(int i=0; i<additionalTabs; ++i)	{
//		std::cout<<'\t';
//	}

//	std::cout<<"Nb call"<<'\t'
//			 <<"Time (ms)"<<'\t'
//			 <<"Chain time (ms)"<<'\t'
//			 <<"Time (/call)"<<'\t'
//			 <<"Percent (total)"<<'\t'
//			 <<"Name\t\t\t\t\t \033[0m"<<std::endl;
//}



//unsigned AdvancedTimer::TimeStat::getMaxLevel(unsigned currLevel) const
//{
//	unsigned maxLevel = currLevel;
//	for (std::map<std::string,TimeStat::SPtr >::const_iterator it = m_map.cbegin();it != m_map.cend();it++)
//	{
//        if (it->second->m_start_end.size())
//			maxLevel = std::max(maxLevel,it->second->getMaxLevel(currLevel+1));
//	}
//	return maxLevel;
//}


//void AdvancedTimer::clear() {
//    s_stats[s_curStat].clear();
//    s_stats[s_curStat].start();
//    for (auto it=s_ValMap[s_curStat].begin(); it!=s_ValMap[s_curStat].end(); it++)
//        it->second->clear();

//    s_curlevel = &s_stats[s_curStat];
//    s_curlevel->m_start=getTime();
//    s_curlevel->m_time_since_start=0;

//    s_curLevelVal = &s_ValMap[s_curStat];
//}

//void AdvancedTimer::save() {
////    if (!s_update_prev) return;

//    s_stats[s_curStat].stop();
//    s_curStat = (s_curStat+1)%2;
//    clear();
//    s_counter++;
//}

//unsigned AdvancedTimer::getCounter() {
//    return s_counter;
//}


////void TimerScheduler::execute()
////{
////	AdvancedTimer::save();
////	if(d_printLog.getValue())
////	{
////		std::cout<<"|---------------------------------------------------------------------------------------------------|"<<std::endl;
////		std::cout<<"|------------------------------------------NEW INTEGRATION------------------------------------------|"<<std::endl;
////		std::cout<<"|---------------------------------------------------------------------------------------------------|"<<std::endl<<std::endl;
////		double elapsed = 0;
////		unsigned maxLevel = AdvancedTimer::getLast().getMaxLevel(0);
////		int nbCharLevel = (maxLevel + ((int) (log(maxLevel)/log(10)  +1) /*#digits*/));
////		int additionalTabs = maxLevel<=3 ? 0 : (nbCharLevel/4+  ((nbCharLevel%4)!=0) -2) ;
////		AdvancedTimer::getLast().printHeader(maxLevel,additionalTabs);
////		AdvancedTimer::getLast().print(0,AdvancedTimer::getLast().m_ellTotal/1000.0,maxLevel,elapsed,additionalTabs);
////		std::cout<<std::endl<<"TOTAL TIME : "<< AdvancedTimer::getLast().m_ellTotal/1000.0<<"\t";
////		std::cout<<"IDLE TIME : "<< AdvancedTimer::getLast().m_ellTotal/1000.0 - elapsed<<"\t";
////		std::cout<<"PERCENT IDLE : "<< (1-elapsed/(AdvancedTimer::getLast().m_ellTotal/1000.0))*100<<"\t"<<std::endl<<std::endl;
////		std::cout<<"|---------------------------------------------------------------------------------------------------|"<<std::endl<<std::endl;

////	}
////	AdvancedTimer::clear();


////}

//}
