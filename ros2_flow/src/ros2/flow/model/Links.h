#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <ros2/flow/model/DataNode.h>

namespace ros2::flow {

template<class T>
class DataLinkIn : public BaseDataLink {
public:
    DataLinkIn(const BaseDataLink::InitLink & init)
    : BaseDataLink(init)
    , m_link(NULL) {
        this->m_option = LinkOption::IN;
    }

    inline DataNode<T> * getLink() { m_link; }

    inline bool canConnect(BaseData * l) {
        return dynamic_cast<DataNode<T>*>(l);
    }

    inline void connect(BaseData * l) override {
        m_link = dynamic_cast<DataNode<T>*>(l);
    }

    inline bool isConnected() override { return m_link != NULL; }

    void notify() {
        //this->m_owner->notify(this);
    }

    const T * getValue() const {
        if (! m_link) {
            std::cerr << "Trying to access link that is not connected !!!! " << std::endl;
            return NULL;
        }
        return m_link->getValue();
    }

private:
    DataNode<T> * m_link;
};

template<class T>
class DataLinkOut : public BaseDataLink {
public:
    DataLinkOut(const BaseDataLink::InitLink & init)
    : BaseDataLink(init)
    , m_link(NULL) {
        this->m_option = LinkOption::IN;
    }

    inline DataNode<T> * getLink() { m_link; }

    inline bool canConnect(BaseData * l) {
        return dynamic_cast<DataNode<T>*>(l);
    }

    inline void connect(BaseData * l) override {
        m_link = dynamic_cast<DataNode<T>*>(l);
    }

    bool isConnected() override { return m_link!=NULL; }

    T * beginEdit() {
        if (! m_link) {
            std::cerr << "Trying to access link that is not connected !!!! " << std::endl;
            return NULL;
        }

        return NULL;
    }

    void endEdit() {
        if (! m_link) {
            std::cerr << "Trying to access link that is not connected !!!! " << std::endl;
            return ;
        }

        return m_link->endEdit();
    }

private:
    DataNode<T>* m_link;
};

}
