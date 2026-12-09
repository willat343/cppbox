#ifndef CPPBOX_IMPL_CLASSIFIERS_HPP
#define CPPBOX_IMPL_CLASSIFIERS_HPP

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "cppbox/classifiers.hpp"
#include "cppbox/exceptions.hpp"
#include "cppbox/time_intervals.hpp"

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

template<std::totally_ordered T_, IsTimePoint Time_>
inline WindowClassifier<T_, Time_>::WindowClassifier(const Duration window_duration_,
        std::unique_ptr<ClassifierBase<T>> classifier_)
    : window_duration_(window_duration_), classifier_(std::move(classifier_)) {
    throw_if(window_duration_ <= Duration::zero(), "Window classifier window duration must be positive.",
            std::invalid_argument);
    throw_if(!this->classifier_, "Window classifier needs a value classifier.", std::invalid_argument);
}

template<std::totally_ordered T_, IsTimePoint Time_>
inline bool WindowClassifier<T_, Time_>::add(const Time time, const T& value) {
    throw_if(final_up_to_ == Time::max(), "Window classifier cannot add values once finalised.");
    throw_if(last_time_ && time < *last_time_, "Window classifier values must be added chronologically.",
            std::invalid_argument);
    last_time_ = time;
    const bool classification = classifier_->classify(value);
    if (classification) {
        // Start a run from the first value classified as true, if not already in one
        if (!run_start_) {
            run_start_ = time;
        }
        // Once the run lasts the window duration, it is true up to the value, extending an overlapping last interval
        if (time - *run_start_ >= window_duration()) {
            if (!intervals_.empty() && intervals_.back().end() >= *run_start_) {
                intervals_.back().end() = time;
            } else {
                intervals_.emplace_back(*run_start_, time);
            }
            final_up_to_ = time;
        }
    } else {
        run_start_.reset();
        final_up_to_ = time;
    }
    return classification;
}

template<std::totally_ordered T_, IsTimePoint Time_>
inline bool WindowClassifier<T_, Time_>::classify(const Time time) const {
    throw_if(!is_final_up_to(time), "Window classifier classification is not final at the time.");
    throw_if(removed_before_ && time < *removed_before_,
            "Window classifier true intervals were removed before the time.");
    return contains_sorted_disjoint(intervals(), time);
}

template<std::totally_ordered T_, IsTimePoint Time_>
inline void WindowClassifier<T_, Time_>::finalise() {
    final_up_to_ = Time::max();
}

template<std::totally_ordered T_, IsTimePoint Time_>
inline auto WindowClassifier<T_, Time_>::final_up_to() const -> const std::optional<Time>& {
    return final_up_to_;
}

template<std::totally_ordered T_, IsTimePoint Time_>
inline auto WindowClassifier<T_, Time_>::intervals() const -> const std::deque<TimeInterval<Time>>& {
    return intervals_;
}

template<std::totally_ordered T_, IsTimePoint Time_>
inline bool WindowClassifier<T_, Time_>::is_final_up_to(const Time time) const {
    return final_up_to() && *final_up_to() >= time;
}

template<std::totally_ordered T_, IsTimePoint Time_>
inline void WindowClassifier<T_, Time_>::remove_before(const Time time) {
    while (!intervals_.empty() && intervals_.front().end() < time) {
        intervals_.pop_front();
    }
    removed_before_ = removed_before_ ? std::max(*removed_before_, time) : time;
}

template<std::totally_ordered T_, IsTimePoint Time_>
inline auto WindowClassifier<T_, Time_>::window_duration() const -> Duration {
    return window_duration_;
}

}

#endif
