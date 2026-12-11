//
// Created by Daniel Garcia on 12/11/2026.
//

#ifndef ADVENTOFCODE_INPLACE_VECTOR_H
#define ADVENTOFCODE_INPLACE_VECTOR_H

#include <array>
#include <algorithm>

namespace aoc {

    template <typename T, size_t Cap>
    class inplace_vector {
    public:
        using array_t = std::array<T, Cap>;
    private:
        array_t m_data;
        size_t m_size = 0;
    public:
        using iterator = array_t::iterator;
        using const_iterator = array_t::const_iterator;
        using const_pointer = array_t::const_pointer;
        using const_reference = array_t::const_reference;
        using const_reverse_iterator = array_t::const_reverse_iterator;
        using difference_type = array_t::difference_type;
        using pointer = array_t::pointer;
        using reference = array_t::reference;
        using reverse_iterator = array_t::reverse_iterator;
        using size_type = array_t::size_type;
        using value_type = array_t::value_type;

        inplace_vector() = default;
        inplace_vector(std::initializer_list<T> list) : m_size{list.size()} {
            if (m_size > Cap) {
                throw std::length_error{"Initializer list is too large for capacity."};
            }
            auto dst = m_data.begin();
            for (auto src = list.begin(); src != list.end(); ++src, ++dst) {
                *dst = *src;
            }
        }

        T* data() noexcept { return m_data.data(); }
        [[nodiscard]] const T* data() const noexcept { return m_data.data(); }

        auto begin() { return m_data.begin(); }
        auto end() { return m_data.begin() + m_size; }
        auto cbegin() { return m_data.cbegin(); }
        auto cend() { return m_data.cbegin() + m_size; }
        [[nodiscard]] auto begin() const { return m_data.begin(); }
        [[nodiscard]] auto end() const { return m_data.begin() + m_size; }

        [[nodiscard]] auto size() const { return m_size; }
        [[nodiscard]] constexpr auto capacity() const noexcept { return Cap; }

        void clear() noexcept { m_size = 0; }

        void push_back(T value) {
            if (m_size == Cap) {
                throw std::length_error{"Cannot push_back on an full vector."};
            }
            m_data[m_size++] = std::move(value);
        }

        template <typename... Args>
        void emplace_back(Args&&... args) {
            if (m_size == Cap) {
                throw std::length_error{"Cannot emplace_back on an full vector."};
            }
            m_data[m_size++] = T(std::forward<Args>(args)...);
        }

        iterator insert(const_iterator pos, const T& value) {
            if (m_size + 1 > Cap) {
                throw std::length_error{"Cannot insert on a vector without enough space."};
            }
            const auto retval = begin() + std::distance(cbegin(), pos);
            std::rotate(pos, pos + 1, m_data.end());
            *pos = value;
            return pos;
        }

        iterator insert(const_iterator pos, T&& value) {
            if (m_size + 1 > Cap) {
                throw std::length_error{"Cannot insert on a vector without enough space."};
            }
            const auto retval = begin() + std::distance(cbegin(), pos);
            std::rotate(retval, retval + 1, m_data.end());
            *retval = std::move(value);
            return retval;
        }

        iterator insert(const_iterator pos, size_type count, const T& value) {
            if (count == 0) {
                return pos;
            }
            else if (m_size + count > Cap) {
                throw std::length_error{"Cannot insert on a vector without enough space."};
            }
            const auto retval = begin() + std::distance(cbegin(), pos);
            std::rotate(retval, retval + count, m_data.end());
            auto next = retval;
            for (; count > 0; --count, ++next) { *next = value; }
            return retval;
        }

        template<std::input_iterator InputIt> requires requires (InputIt i) { { *i } -> std::convertible_to<T>; }
        iterator insert(const_iterator pos, InputIt first, InputIt last) {
            const auto s = std::distance(first, last);
            const auto retval = begin() + std::distance(cbegin(), pos);
            if (s == 0) {
                return retval;
            }
            else if (m_size + s > Cap) {
                throw std::length_error{"Cannot insert on a vector without enough space."};
            }
            std::rotate(retval, retval + s, m_data.end());
            std::copy_n(first, s, retval);
            return retval;
        }

        iterator insert(const_iterator pos, std::initializer_list<T> ilist) {
            return insert(pos, ilist.begin(), ilist.end());
        }

        template<std::ranges::range R> requires std::convertible_to<std::ranges::range_value_t<R>, T>
        constexpr iterator insert_range(const_iterator pos, R&& r) {
            return insert(pos, std::begin(r), std::end(r));
        }

        template<std::ranges::range R> requires std::convertible_to<std::ranges::range_value_t<R>, T>
        void append_range(R&& rg) {
            insert_range(end(), rg);
        }

        iterator erase(const_iterator pos) {
            return erase(pos, pos + 1);
        }

        iterator erase(const_iterator first, const_iterator last) {
            const auto f = begin() + std::distance(cbegin(), first);
            const auto l = begin() + std::distance(cbegin(), last);
            const auto s = std::distance(f, l);
            std::rotate(f, l, end());
            m_size -= s;
            std::destroy_n(end(), s);
            return end();
        }

        T& at(const size_t index) {
            if (index >= m_size) {
                throw std::range_error{"Cannot access index beyond end of vector."};
            }
            return m_data[index];
        }
        [[nodiscard]] const T& at(const size_t index) const {
            if (index >= m_size) {
                throw std::range_error{"Cannot access index beyond end of vector."};
            }
            return m_data[index];
        }

        T& operator[](const size_t index) { return m_data[index]; }
    };

    static_assert(std::ranges::random_access_range<decltype(std::declval<inplace_vector<int, 1>>())>);

} /* namespace aoc */

#endif //ADVENTOFCODE_INPLACE_VECTOR_H
