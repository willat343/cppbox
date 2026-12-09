#ifndef CPPBOX_IMPL_CLASSIFIERS_HPP
#define CPPBOX_IMPL_CLASSIFIERS_HPP

#include <stdexcept>

#include "cppbox/classifiers.hpp"
#include "cppbox/exceptions.hpp"

namespace cppbox {

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline ThresholdClassifier<T_, Compare_>::ThresholdClassifier(const T& threshold_) : threshold_(threshold_) {}

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline bool ThresholdClassifier<T_, Compare_>::classify(const T& value) {
    return Compare{}(value, threshold_);
}

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline auto ThresholdClassifier<T_, Compare_>::threshold() const -> const T& {
    return threshold_;
}

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline SchmittTrigger<T_, Compare_>::SchmittTrigger(const T& lower_threshold_, const T& upper_threshold_,
        const bool state_)
    : lower_threshold_(lower_threshold_), upper_threshold_(upper_threshold_), state_(state_) {
    throw_if(!(lower_threshold_ <= upper_threshold_),
            "Schmitt trigger lower threshold must be less than or equal to its upper threshold.",
            std::invalid_argument);
}

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline bool SchmittTrigger<T_, Compare_>::classify(const T& value) {
    if (Compare{}(value, lower_threshold_) && Compare{}(value, upper_threshold_)) {
        state_ = true;
    } else if (Compare{}(lower_threshold_, value) && Compare{}(upper_threshold_, value)) {
        state_ = false;
    }
    return state_;
}

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline auto SchmittTrigger<T_, Compare_>::lower_threshold() const -> const T& {
    return lower_threshold_;
}

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline auto SchmittTrigger<T_, Compare_>::upper_threshold() const -> const T& {
    return upper_threshold_;
}

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline void SchmittTrigger<T_, Compare_>::set_state(const bool state_) {
    this->state_ = state_;
}

template<std::totally_ordered T_, std::relation<T_, T_> Compare_>
inline bool SchmittTrigger<T_, Compare_>::state() const {
    return state_;
}

}

#endif
