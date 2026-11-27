#pragma once
#include <type_traits>
#include <functional>
#include <concepts>
#include <memory>
#include <utility>

namespace vision::core {

    template<typename T>
    concept is_functional = std::is_function_v<T>;

    template<is_functional Func>
    class function;

    template<typename R, typename... Args>
    class function<R(Args...)> {
        public:
            constexpr function() noexcept = default;
            constexpr function(std::nullptr_t) noexcept {}

            function(const function& other)
                : m_callable(other.m_callable ? other.m_callable->clone() : nullptr) {}

            function(function&&) noexcept = default;

            // accepts function pointers, functors, and lambdas (capturing or not)
            template<typename F>
                requires (!std::same_as<std::decay_t<F>, function> &&
                          std::is_invocable_r_v<R, std::decay_t<F>&, Args...>)
            function(F&& f)
                : m_callable(std::make_unique<callable_impl<std::decay_t<F>>>(std::forward<F>(f))) {}

            function& operator=(const function& other) {
                m_callable = other.m_callable ? other.m_callable->clone() : nullptr;
                return *this;
            }

            function& operator=(function&&) noexcept = default;

            function& operator=(std::nullptr_t) noexcept {
                m_callable.reset();
                return *this;
            }

            template<typename F>
                requires (!std::same_as<std::decay_t<F>, function> &&
                          std::is_invocable_r_v<R, std::decay_t<F>&, Args...>)
            function& operator=(F&& f) {
                m_callable = std::make_unique<callable_impl<std::decay_t<F>>>(std::forward<F>(f));
                return *this;
            }

            template<typename F>
                requires (!std::same_as<std::decay_t<F>, function> &&
                          std::is_invocable_r_v<R, std::decay_t<F>&, Args...>)
            void push(F&& f) {
                m_callable = std::make_unique<callable_impl<std::decay_t<F>>>(std::forward<F>(f));
            }

            R operator()(Args... args) const {
                return m_callable->invoke(std::forward<Args>(args)...);
            }

            constexpr bool empty() const noexcept {
                return m_callable == nullptr;
            }

            constexpr explicit operator bool() const noexcept {
                return !empty();
            }

        private:
            struct callable_base {
                virtual R invoke(Args&&... args) const = 0;
                virtual std::unique_ptr<callable_base> clone() const = 0;
                virtual ~callable_base() = default;
            };

            template<typename F>
            struct callable_impl final : callable_base {
                F f;
                explicit callable_impl(F func) : f(std::move(func)) {}

                R invoke(Args&&... args) const override {
                    return std::invoke(f, std::forward<Args>(args)...);
                }

                std::unique_ptr<callable_base> clone() const override {
                    return std::make_unique<callable_impl>(f);
                }
            };

            std::unique_ptr<callable_base> m_callable;
    };

    template<typename Func>
    inline constexpr bool operator==(const function<Func>& func, std::nullptr_t) noexcept {
        return func.empty();
    }

    template<typename Func>
    inline constexpr bool operator==(std::nullptr_t, const function<Func>& func) noexcept {
        return func.empty();
    }

    template<typename Func>
    inline constexpr bool operator!=(const function<Func>& func, std::nullptr_t) noexcept {
        return !func.empty();
    }

    template<typename Func>
    inline constexpr bool operator!=(std::nullptr_t, const function<Func>& func) noexcept {
        return !func.empty();
    }
}