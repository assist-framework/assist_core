#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <map>
#include <set>
#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/qt/DataWidget.h>
#include <ros2/flow/data/Data.h>
#include <ros2/flow/qt/GenericWidget.h>
#include <ros2/flow/qt/SimpleDataWidget.h>

namespace ros2::flow::qt {

class DataWidgetFactory {
public:

    static DataWidgetFactory * getFactory();

    class BaseCreator {
    public:
        typedef std::shared_ptr<BaseCreator> SPtr;

        virtual bool canCreate(BaseData *) = 0;

        virtual DataWidget * create(QWidget *, BaseData * ) = 0;
    };

    template<class DATA,class WIDGET>
    class Creator : public BaseCreator{
    public:
        bool canCreate(BaseData * d) override {
            return dynamic_cast<DATA*>(d)!=NULL;
        }

        DataWidget * create(QWidget * parent, BaseData * d) override {
            return new GenericDataWidget<DATA,WIDGET>(parent,(DATA*) d);
        }
    };

    class RegisterClass {
    public:
        template<class DATA,class WIDGET>
        static RegisterClass add() {
            getFactory()->m_creators.push_back(BaseCreator::SPtr(new Creator<DATA,WIDGET>()));
            return RegisterClass();
        }

        operator int() { return 0; }
    };

    DataWidget * create(QWidget * parent, BaseData * d) {
        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i]->canCreate(d))
                return getFactory()->m_creators[i]->create(parent,d);
        }

        return new SimpleDataWidget(parent,d);
    }

private:
    std::vector<BaseCreator::SPtr> m_creators;

    DataWidgetFactory() {}
};

}
