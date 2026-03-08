#pragma once

#include <memory>
#include <vector>
#include <type_traits>

namespace assist::core {

template<typename ReturnT>
class BaseIterable {
public:

    struct AnyIterable {

        struct IteratorConcept {
            virtual ~IteratorConcept() = default;
            virtual void increment() = 0;
            virtual ReturnT* deref() const = 0;
            virtual bool equals(const IteratorConcept&) const = 0;
            virtual std::unique_ptr<IteratorConcept> clone() const = 0;
        };

        class iterator {
        public:

            iterator() = default;

            iterator(std::unique_ptr<IteratorConcept> impl)
                : m_impl(std::move(impl)) {}

            iterator(const iterator& other)
                : m_impl(other.m_impl->clone()) {}

            iterator& operator=(const iterator& other) {
                m_impl = other.m_impl->clone();
                return *this;
            }

            iterator(iterator&&) noexcept = default;
            iterator& operator=(iterator&&) noexcept = default;

            iterator& operator++() {
                if (m_impl) m_impl->increment();
                return *this;
            }

            ReturnT* operator*() const {
                return m_impl ? m_impl->deref() : nullptr;
            }

            bool operator==(const iterator& other) const {
                if (!m_impl || !other.m_impl)
                    return m_impl.get() == other.m_impl.get();
                return m_impl->equals(*other.m_impl);
            }

            bool operator!=(const iterator& other) const {
                return !(*this == other);
            }

        private:
            std::unique_ptr<IteratorConcept> m_impl;
        };

        struct RangeConcept {
            virtual ~RangeConcept() = default;
            virtual iterator begin() const = 0;
            virtual iterator end() const = 0;
            virtual std::size_t size() const = 0;
            virtual bool empty() const = 0;
            virtual std::unique_ptr<RangeConcept> clone() const = 0;
        };

        AnyIterable(const AnyIterable& other)
            : m_range(other.m_range->clone()) {}

        AnyIterable& operator=(const AnyIterable& other) {
            m_range = other.m_range->clone();
            return *this;
        }

        AnyIterable(AnyIterable&&) noexcept = default;
        AnyIterable& operator=(AnyIterable&&) noexcept = default;

        template<typename RangeModelT>
        AnyIterable(RangeModelT model)
            : m_range(std::make_unique<RangeModelT>(std::move(model))) {}

        iterator begin() const { return m_range->begin(); }
        iterator end() const { return m_range->end(); }

        std::size_t size() const { return m_range->size(); }
        bool empty() const { return m_range->empty(); }

    private:
        std::unique_ptr<RangeConcept> m_range;
    };

    virtual AnyIterable getIterable() = 0;
    virtual ~BaseIterable() = default;
};

//////////////////////////////////////////////////////////////
// Identity
//////////////////////////////////////////////////////////////

struct IdentityPtr {

    template<typename T>
    T* operator()(T* v) const {
        return v;
    }

    template<typename T>
    T* operator()(std::shared_ptr<T> const& v) const {
        return v.get();
    }
};

//////////////////////////////////////////////////////////////
// TransformIterable
//////////////////////////////////////////////////////////////

template<typename ReturnT, typename Container, typename Func>
class TransformIterable : public BaseIterable<ReturnT> {

public:

    TransformIterable(Container& c, Func f)
        : container(c), func(f) {}

    typename BaseIterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            Container& container;
            Func func;

            RangeModel(Container& c, Func f)
                : container(c), func(f) {}

            struct Iterator : AnyIterable::IteratorConcept {

                typename Container::iterator it;
                const Func* func;

                Iterator(typename Container::iterator i, const Func* f)
                    : it(i), func(f) {}

                void increment() override { ++it; }

                ReturnT* deref() const override {
                    return (*func)(*it);
                }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    auto* o = dynamic_cast<const Iterator*>(&other);
                    return o && it == o->it;
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(it, func);
                }
            };

            typename AnyIterable::iterator begin() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(container.begin(), &func));
            }

            typename AnyIterable::iterator end() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(container.end(), &func));
            }

            std::size_t size() const override { return container.size(); }
            bool empty() const override { return container.empty(); }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(RangeModel(container, func));
    }

private:
    Container& container;
    Func func;
};

//////////////////////////////////////////////////////////////
// FilterIterable
//////////////////////////////////////////////////////////////

template<typename ReturnT, typename Container, typename Func>
class FilterIterable : public BaseIterable<ReturnT> {

public:

    FilterIterable(Container& c, Func f)
        : container(c), func(f) {}

    typename BaseIterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            Container& container;
            Func func;

            RangeModel(Container& c, Func f)
                : container(c), func(f) {}

            struct Iterator : AnyIterable::IteratorConcept {

                typename Container::iterator it;
                typename Container::iterator end;
                const Func* func;
                ReturnT* current = nullptr;

                Iterator(
                    typename Container::iterator i,
                    typename Container::iterator e,
                    const Func* f)
                    : it(i), end(e), func(f)
                {
                    advance();
                }

                void advance() {
                    while (it != end) {
                        current = (*func)(*it);
                        if (current)
                            return;
                        ++it;
                    }
                    current = nullptr;
                }

                void increment() override {
                    ++it;
                    advance();
                }

                ReturnT* deref() const override {
                    return current;
                }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    auto* o = dynamic_cast<const Iterator*>(&other);
                    return o && it == o->it;
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(*this);
                }
            };

            typename AnyIterable::iterator begin() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(
                        container.begin(),
                        container.end(),
                        &func));
            }

            typename AnyIterable::iterator end() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(
                        container.end(),
                        container.end(),
                        &func));
            }

            std::size_t size() const override { return 0; }
            bool empty() const override { return begin() == end(); }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(RangeModel(container, func));
    }

private:
    Container& container;
    Func func;
};

//////////////////////////////////////////////////////////////
// SingleValueIterable
//////////////////////////////////////////////////////////////

template<typename ReturnT>
class SingleValueIterable : public BaseIterable<ReturnT> {

public:

    explicit SingleValueIterable(ReturnT* ptr)
        : m_ptr(ptr) {}

    typename BaseIterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            ReturnT* ptr;

            RangeModel(ReturnT* p) : ptr(p) {}

            struct Iterator : AnyIterable::IteratorConcept {

                ReturnT* ptr;
                bool end;

                Iterator(ReturnT* p, bool e)
                    : ptr(p), end(e) {}

                void increment() override { end = true; }

                ReturnT* deref() const override { return ptr; }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    auto* o = dynamic_cast<const Iterator*>(&other);
                    return o && end == o->end;
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(*this);
                }
            };

            typename AnyIterable::iterator begin() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(ptr, false));
            }

            typename AnyIterable::iterator end() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(ptr, true));
            }

            std::size_t size() const override { return ptr ? 1 : 0; }
            bool empty() const override { return ptr == nullptr; }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(RangeModel(m_ptr));
    }

private:
    ReturnT* m_ptr;
};

//////////////////////////////////////////////////////////////
// MultiIterable (concat)
//////////////////////////////////////////////////////////////

template<typename ReturnT>
class MultiIterableImpl : public BaseIterable<ReturnT> {

public:

    MultiIterableImpl(std::vector<typename BaseIterable<ReturnT>::AnyIterable> ranges)
        : m_ranges(std::move(ranges)) {}

    typename BaseIterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            std::vector<AnyIterable> ranges;

            RangeModel(std::vector<AnyIterable> r)
                : ranges(std::move(r)) {}

            struct Iterator : AnyIterable::IteratorConcept {

                size_t rangeIndex;
                std::vector<AnyIterable>* ranges;
                typename AnyIterable::iterator current;
                typename AnyIterable::iterator end;

                Iterator(size_t idx, std::vector<AnyIterable>* r)
                    : rangeIndex(idx), ranges(r)
                {
                    if (idx < r->size()) {
                        current = (*r)[idx].begin();
                        end = (*r)[idx].end();
                        advanceIfNeeded();
                    }
                }

                void advanceIfNeeded() {
                    while (rangeIndex < ranges->size() && current == end) {
                        ++rangeIndex;
                        if (rangeIndex < ranges->size()) {
                            current = (*ranges)[rangeIndex].begin();
                            end = (*ranges)[rangeIndex].end();
                        }
                    }
                }

                void increment() override {
                    ++current;
                    advanceIfNeeded();
                }

                ReturnT* deref() const override {
                    return *current;
                }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    auto* o = dynamic_cast<const Iterator*>(&other);
                    return o && rangeIndex == o->rangeIndex &&
                           (rangeIndex >= ranges->size() || current == o->current);
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(*this);
                }
            };

            typename AnyIterable::iterator begin() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(0, const_cast<std::vector<AnyIterable>*>(&ranges)));
            }

            typename AnyIterable::iterator end() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(ranges.size(), const_cast<std::vector<AnyIterable>*>(&ranges)));
            }

            std::size_t size() const override {
                size_t s = 0;
                for (auto& r : ranges) s += r.size();
                return s;
            }

            bool empty() const override {
                for (auto& r : ranges)
                    if (!r.empty())
                        return false;
                return true;
            }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(RangeModel(m_ranges));
    }

private:
    std::vector<typename BaseIterable<ReturnT>::AnyIterable> m_ranges;
};

//////////////////////////////////////////////////////////////
// helpers
//////////////////////////////////////////////////////////////

template<typename ReturnT, typename Container>
auto makeContainerIterable(Container& c) {
    return TransformIterable<ReturnT, Container, IdentityPtr>(c, IdentityPtr{}).getIterable();
}

template<typename ReturnT, typename Container, typename Func>
auto makeTransformIterable(Container& c, Func f) {
    return TransformIterable<ReturnT, Container, Func>(c, f).getIterable();
}

template<typename ReturnT, typename Container, typename Func>
auto makeFilterIterable(Container& c, Func f) {
    return FilterIterable<ReturnT, Container, Func>(c, f).getIterable();
}

template<typename ReturnT>
auto makeSingleIterable(ReturnT* ptr) {
    return SingleValueIterable<ReturnT>(ptr).getIterable();
}

// template<typename ReturnT, typename... Args>
// auto makeMultiIterable(Args&&... args) {

//     std::vector<typename BaseIterable<ReturnT>::AnyIterable> v;

//     v.reserve(sizeof...(Args));

//     (v.emplace_back(std::forward<Args>(args)), ...);

//     return MultiIterableImpl<ReturnT>(std::move(v)).getIterable();
// }

template<typename ReturnT>
class MultiIterableBuilder {

    using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

public:

    MultiIterableBuilder() = default;

    MultiIterableBuilder& add(AnyIterable iterable) {
        m_ranges.emplace_back(std::move(iterable));
        return *this;
    }

    template<typename Container>
    MultiIterableBuilder& addContainer(Container& c) {
        m_ranges.emplace_back(makeContainerIterable<ReturnT>(c));
        return *this;
    }

    template<typename Container, typename Func>
    MultiIterableBuilder& addTransform(Container& c, Func f) {
        m_ranges.emplace_back(makeTransformIterable<ReturnT>(c,f));
        return *this;
    }

    template<typename Container, typename Func>
    MultiIterableBuilder& addFilter(Container& c, Func f) {
        m_ranges.emplace_back(makeFilterIterable<ReturnT>(c,f));
        return *this;
    }

    MultiIterableBuilder& addSingle(ReturnT* ptr) {
        m_ranges.emplace_back(makeSingleIterable<ReturnT>(ptr));
        return *this;
    }

    operator AnyIterable() {
        return MultiIterableImpl<ReturnT>(std::move(m_ranges)).getIterable();
    }

    AnyIterable build() {
        return MultiIterableImpl<ReturnT>(std::move(m_ranges)).getIterable();
    }

private:

    std::vector<AnyIterable> m_ranges;
};

template<typename ReturnT>
MultiIterableBuilder<ReturnT> makeMultiIterable() {
    return MultiIterableBuilder<ReturnT>();
}

template<typename ReturnT>
auto makeEmptyIterable() {
    return MultiIterableImpl<ReturnT>({}).getIterable();
}

}

namespace assist {

template<class ReturnT>
using Iterable = typename core::BaseIterable<ReturnT>::AnyIterable;

}
