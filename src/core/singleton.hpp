#pragma once
#include <type_traits>
namespace vision::core {

    template <typename T>
    concept singleton_class = std::is_class<T>::value;

    template <singleton_class T>
    class singleton {
        public:
            singleton() = default;
            virtual ~singleton() = default;
    
            singleton(const singleton&) = delete;
            singleton(singleton&&) = delete;
    
            singleton& operator=(const singleton&) = delete;
            singleton& operator=(singleton&&) = delete;
    
            [[nodiscard]] static T& instance();
    };

    template <singleton_class T>    
    inline T& singleton<T>::instance() {
        static auto instance = T { };
        return instance;  
    }
}