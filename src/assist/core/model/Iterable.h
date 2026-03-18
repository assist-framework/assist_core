#pragma once

#include <memory>
#include <vector>
#include <type_traits>
#include <utility>

namespace assist::core {

//////////////////////////////////////////////////////////////
// Storage helper
// garde une référence si lvalue
// possède l'objet si rvalue
//////////////////////////////////////////////////////////////

template<class T>
class Storage {

    using Decayed = std::decay_t<T>;

public:

    Storage(const Decayed& v)
        : ptr(&v) {}

    Storage(Decayed&& v)
        : owned(std::make_shared<Decayed>(std::move(v))),
          ptr(owned.get()) {}

    Storage(const Storage&) = default;
    Storage& operator=(const Storage&) = default;

    const Decayed& get() const { return *ptr; }

private:

    std::shared_ptr<Decayed> owned;
    const Decayed* ptr = nullptr;
};

//////////////////////////////////////////////////////////////
// BaseIterable
//////////////////////////////////////////////////////////////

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

        struct NullIterator : IteratorConcept {

            void increment() override {}

            ReturnT* deref() const override {
                return nullptr;
            }

            bool equals(const IteratorConcept& other) const override {
                return dynamic_cast<const NullIterator*>(&other) != nullptr;
            }

            std::unique_ptr<IteratorConcept> clone() const override {
                return std::make_unique<NullIterator>();
            }
        };

        class iterator {
        public:
            using difference_type = long;
            using value_type = ReturnT;
            using pointer = ReturnT*;
            using reference = ReturnT&;
            using iterator_category = std::forward_iterator_tag;

            iterator() = delete;

            iterator(std::unique_ptr<IteratorConcept> impl)
            : m_impl(std::move(impl)) {}

            iterator(const iterator& other)
            : m_impl(other.m_impl->clone())
            {}

            iterator& operator=(const iterator& other) {
                if (this != &other) m_impl = other.m_impl->clone();
                return *this;
            }

            iterator(iterator&&) noexcept = default;
            iterator& operator=(iterator&&) noexcept = default;

            iterator& operator++() {
                m_impl->increment();
                return *this;
            }

            ReturnT* operator*() const {
                return m_impl->deref();
            }

            bool operator==(const iterator& other) const {
                if (typeid(*m_impl) != typeid(*other.m_impl)) return false;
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

            virtual bool empty() const = 0;

            virtual std::unique_ptr<RangeConcept> clone() const = 0;
        };

        AnyIterable() = delete;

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
    T* operator()(const T& v) const { return const_cast<T*>(&v); }

    template<typename T>
    T* operator()(T* v) const { return v; }

    template<typename T>
    T* operator()(const std::shared_ptr<T>& v) const { return v.get(); }
};
//////////////////////////////////////////////////////////////
// TransformIterable
//////////////////////////////////////////////////////////////

template<typename ReturnT, typename Container, typename Func>
class TransformIterable : public BaseIterable<ReturnT> {

    Storage<Container> container;
    Func func;

public:

    TransformIterable(Container&& c, Func f)
        : container(std::forward<Container>(c)), func(f) {}

    typename BaseIterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            Storage<Container> container;
            Func func;

            RangeModel(Storage<Container> c, Func f)
                : container(std::move(c)), func(f) {}

            struct Iterator : AnyIterable::IteratorConcept {
                using ContainerType = std::remove_reference_t<Container>;   // Décay si c'est une référence
                using iterator_type = decltype(std::declval<const ContainerType&>().begin());

                iterator_type it;
                iterator_type end;
                const Func* func;

                Iterator(iterator_type i, iterator_type e, const Func* f)
                    : it(i), end(e), func(f) {}

                void increment() override { ++it; }

                ReturnT* deref() const override {
                    return (*func)(*it);
                }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    if (typeid(*this) != typeid(other)) return false;
                    const auto& o = static_cast<const Iterator&>(other);
                    return it == o.it;
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(*this);
                }
            };

            typename AnyIterable::iterator begin() const override {
                const auto& c = container.get();
                return typename AnyIterable::iterator(std::make_unique<Iterator>(c.begin(),c.end(),&func));
            }

            typename AnyIterable::iterator end() const override {
                const auto& c = container.get();
                return typename AnyIterable::iterator(std::make_unique<Iterator>(c.end(),c.end(),&func));
            }

            bool empty() const override {
                return container.get().empty();
            }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(
            RangeModel(std::move(container), func)
        );
    }
};

//////////////////////////////////////////////////////////////
// FilterIterable
//////////////////////////////////////////////////////////////

template<typename ReturnT, typename Container, typename Func>
class FilterIterable : public BaseIterable<ReturnT> {
    Storage<Container> container;
    Func func;

public:

    FilterIterable(Container&& c, Func f)
    : container(std::forward<Container>(c)), func(f) {}

    typename BaseIterable<ReturnT>::AnyIterable getIterable() override {
        using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {
            Storage<Container> container;
            Func func;

            RangeModel(Storage<Container> c, Func f)
            : container(std::move(c)), func(f) {}

            struct Iterator : AnyIterable::IteratorConcept {
                using ContainerType = std::remove_reference_t<Container>;   // Décay si c'est une référence
                using iterator_type = decltype(std::declval<const ContainerType&>().begin());

                iterator_type it;
                iterator_type end;
                const Func* func;
                ReturnT* current = nullptr;

                Iterator(iterator_type i, iterator_type e, const Func* f)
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
                    if (typeid(*this) != typeid(other)) return false;
                    const auto& o = static_cast<const Iterator&>(other);
                    return it == o.it;
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(*this);
                }
            };

            typename AnyIterable::iterator begin() const override {

                const auto& c = container.get();

                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(
                        c.begin(),
                        c.end(),
                        &func
                    ));
            }

            typename AnyIterable::iterator end() const override {

                const auto& c = container.get();

                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(
                        c.end(),
                        c.end(),
                        &func
                    ));
            }

            bool empty() const override {
                return begin() == end();
            }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(
            RangeModel(std::move(container), func)
        );
    }
};

template<typename ReturnT>
class SingleValueIterable : public BaseIterable<ReturnT> {

public:

    explicit SingleValueIterable(const ReturnT* ptr)
        : m_ptr(ptr) {}

    typename BaseIterable<ReturnT>::AnyIterable getIterable() override {

        using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

        struct RangeModel : AnyIterable::RangeConcept {

            const ReturnT* ptr;

            RangeModel(const ReturnT* p)
                : ptr(p) {}

            struct Iterator : AnyIterable::IteratorConcept {

                const ReturnT* ptr;
                bool end;

                Iterator(const ReturnT* p, bool e)
                    : ptr(p), end(e) {}

                void increment() override {
                    end = true;
                }

                ReturnT* deref() const override {
                    return const_cast<ReturnT*>(ptr);
                }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    if (typeid(*this) != typeid(other)) return false;
                    const auto& o = static_cast<const Iterator&>(other);
                    return end == o.end;
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(*this);
                }
            };

            typename AnyIterable::iterator begin() const override {

                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(ptr,false)
                );
            }

            typename AnyIterable::iterator end() const override {

                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(ptr,true)
                );
            }

            bool empty() const override {
                return ptr == nullptr;
            }

            std::unique_ptr<typename AnyIterable::RangeConcept> clone() const override {
                return std::make_unique<RangeModel>(*this);
            }
        };

        return AnyIterable(RangeModel(m_ptr));
    }

private:

    const ReturnT* m_ptr;
};

//////////////////////////////////////////////////////////////
// MultiIterableImpl
//////////////////////////////////////////////////////////////

template<typename ReturnT>
class MultiIterableImpl : public BaseIterable<ReturnT> {

    using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

public:

    MultiIterableImpl(std::vector<AnyIterable> ranges)
        : m_ranges(std::move(ranges)) {}

    AnyIterable getIterable() override {

        struct RangeModel : AnyIterable::RangeConcept {
            std::vector<AnyIterable> ranges;

            RangeModel(std::vector<AnyIterable> r)
            : ranges(std::move(r)) {}

            struct Iterator : AnyIterable::IteratorConcept {
                size_t index;
                std::vector<AnyIterable>* ranges;

                typename AnyIterable::iterator current;
                typename AnyIterable::iterator end;

                Iterator(size_t i, std::vector<AnyIterable>* r)
                : index(i)
                , ranges(r)
                , current(i < r->size() ? (*r)[i].begin() : typename AnyIterable::iterator(std::make_unique<typename AnyIterable::NullIterator>()))
                , end(i < r->size() ? (*r)[i].end()   : typename AnyIterable::iterator(std::make_unique<typename AnyIterable::NullIterator>()))
                {
                    advance(); // now advance() can safely overwrite them
                }

                void advance() {
                    while (index < ranges->size()) {
                        current = (*ranges)[index].begin();
                        end = (*ranges)[index].end();

                        if (current != end) return;

                        ++index;
                    }
                }

                void increment() override {
                    ++current;

                    if (current == end) {
                        ++index;
                        advance();
                    }
                }

                ReturnT* deref() const override {
                    return *current;
                }

                bool equals(const typename AnyIterable::IteratorConcept& other) const override {
                    if (typeid(*this) != typeid(other)) return false;
                    const auto& o = static_cast<const Iterator&>(other);
                    return index == o.index && (index >= ranges->size() || current == o.current);
                }

                std::unique_ptr<typename AnyIterable::IteratorConcept> clone() const override {
                    return std::make_unique<Iterator>(*this);
                }
            };

            typename AnyIterable::iterator begin() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(0,
                        const_cast<std::vector<AnyIterable>*>(&ranges))
                );
            }

            typename AnyIterable::iterator end() const override {
                return typename AnyIterable::iterator(
                    std::make_unique<Iterator>(ranges.size(),
                        const_cast<std::vector<AnyIterable>*>(&ranges))
                );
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

        return AnyIterable(RangeModel(std::move(m_ranges)));
    }

private:

    std::vector<AnyIterable> m_ranges;
};

template<typename ReturnT>
struct EmptyIterable : BaseIterable<ReturnT> {
    struct RangeModel : BaseIterable<ReturnT>::AnyIterable::RangeConcept {

        typename BaseIterable<ReturnT>::AnyIterable::iterator begin() const override {
            return typename BaseIterable<ReturnT>::AnyIterable::iterator(std::make_unique<typename BaseIterable<ReturnT>::AnyIterable::NullIterator>());
        }
        typename BaseIterable<ReturnT>::AnyIterable::iterator end() const override {
            return typename BaseIterable<ReturnT>::AnyIterable::iterator(std::make_unique<typename BaseIterable<ReturnT>::AnyIterable::NullIterator>());
        }
        bool empty() const override { return true; }
        std::unique_ptr<typename BaseIterable<ReturnT>::AnyIterable::RangeConcept> clone() const override {
            return std::make_unique<RangeModel>(*this);
        }
    };

    typename BaseIterable<ReturnT>::AnyIterable getIterable() override {
        return typename BaseIterable<ReturnT>::AnyIterable(RangeModel{});
    }
};

//////////////////////////////////////////////////////////////
// helpers
//////////////////////////////////////////////////////////////

template<typename ReturnT, typename Container>
auto makeContainerIterable(Container&& c) {
    return TransformIterable<ReturnT,Container,IdentityPtr>(std::forward<Container>(c), IdentityPtr{}).getIterable();
}

template<typename ReturnT, typename Container, typename Func>
auto makeTransformIterable(Container&& c, Func f) {
    return TransformIterable<ReturnT,Container,Func>(std::forward<Container>(c), f).getIterable();
}

template<typename ReturnT, typename Container, typename Func>
auto makeFilterIterable(Container&& c, Func f) {
    return FilterIterable<ReturnT,Container,Func>(std::forward<Container>(c), f).getIterable();
}

template<typename ReturnT>
auto makeSingleIterable(const ReturnT* ptr) {
    return SingleValueIterable<ReturnT>(ptr).getIterable();
}

template<typename ReturnT>
auto makeEmptyIterable() {
    return EmptyIterable<ReturnT>{}.getIterable();
}

//////////////////////////////////////////////////////////////
// builder
//////////////////////////////////////////////////////////////

template<typename ReturnT>
class MultiIterableBuilder {
    using AnyIterable = typename BaseIterable<ReturnT>::AnyIterable;

public:

    MultiIterableBuilder& add(AnyIterable iterable) {
        m_ranges.emplace_back(std::move(iterable));
        return *this;
    }

    template<typename Container>
    MultiIterableBuilder& addContainer(Container&& c) {
        m_ranges.emplace_back(
            makeContainerIterable<ReturnT>(std::forward<Container>(c))
        );

        return *this;
    }

    template<typename Container, typename Func>
    MultiIterableBuilder& addTransform(Container&& c, Func f) {
        m_ranges.emplace_back(
            makeTransformIterable<ReturnT>(std::forward<Container>(c), f)
        );

        return *this;
    }

    template<typename Container, typename Func>
    MultiIterableBuilder& addFilter(Container&& c, Func f) {
        m_ranges.emplace_back(
            makeFilterIterable<ReturnT>(std::forward<Container>(c), f)
        );

        return *this;
    }

    MultiIterableBuilder& addSingle(const ReturnT* ptr) {
        m_ranges.emplace_back(
            makeSingleIterable<ReturnT>(ptr)
        );

        return *this;
    }

    operator AnyIterable() {
        return build();
    }

    AnyIterable build() {
        return MultiIterableImpl<ReturnT>(
            std::move(m_ranges)
        ).getIterable();
    }

private:

    std::vector<AnyIterable> m_ranges;
};

template<typename ReturnT>
MultiIterableBuilder<ReturnT> makeMultiIterable() {
    return {};
}

}

namespace assist {

template<class ReturnT>
using Iterable = typename core::BaseIterable<ReturnT>::AnyIterable;

}
