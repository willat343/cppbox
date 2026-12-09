#ifndef CPPBOX_CLASSIFIERS_HPP
#define CPPBOX_CLASSIFIERS_HPP

#include <concepts>
#include <deque>
#include <functional>
#include <memory>
#include <optional>

#include "cppbox/time.hpp"
#include "cppbox/time_interval.hpp"

namespace cppbox {

/**
 * @brief Base class of binary classifiers of a value (e.g. as in contact or not), so that the classifier can be chosen
 * at runtime.
 *
 * @tparam T_ value type, totally ordered
 */
template<std::totally_ordered T_>
class ClassifierBase {
public:
    using T = T_;

    /**
     * @brief Destroy the classifier.
     *
     */
    virtual ~ClassifierBase() = default;

    /**
     * @brief Classify a value, updating the state of the classifier if it has one.
     *
     * @param value
     * @return bool classification
     */
    virtual bool classify(const T& value) = 0;
};

/**
 * @brief Binary classifier of a value against a single threshold, classifying it as true (e.g. in contact) if and only
 * if it compares to the threshold, by default if it is greater than the threshold (e.g. `std::less<T>` for less than).
 * The classifier is stateless.
 *
 * @tparam T_ value type, totally ordered (for floating point, a NaN value is classified as false by the standard
 * comparisons)
 * @tparam Compare_ comparison of a value with the threshold
 */
template<std::totally_ordered T_, std::relation<T_, T_> Compare_ = std::greater<T_>>
class ThresholdClassifier : public ClassifierBase<T_> {
public:
    using Base = ClassifierBase<T_>;
    using typename Base::T;
    using Compare = Compare_;

    /**
     * @brief Construct a threshold classifier.
     *
     * @param threshold_ threshold against which a value is compared
     */
    explicit ThresholdClassifier(const T& threshold_);

    /**
     * @brief Classify a value, \f$ c = v \succ \theta \f$, with \f$ \succ \f$ the comparison (by default \f$ > \f$).
     *
     * @param value
     * @return true if the value compares to the threshold
     * @return false otherwise
     */
    bool classify(const T& value) override;

    /**
     * @brief Get the threshold \f$ \theta \f$.
     *
     * @return const T&
     */
    const T& threshold() const;

private:
    // Threshold against which a value is compared
    T threshold_;
};

/**
 * @brief Binary classifier with hysteresis (a Schmitt trigger), with a lower and an upper threshold. It switches to
 * true when a value is beyond both thresholds, to false when both thresholds are beyond a value, and otherwise holds
 * its state. A value is beyond a threshold if it compares to it, by default if it is greater than it, so that the state
 * switches to true above the upper threshold and to false below the lower threshold (with `std::less<T>`, true below
 * the lower threshold and false above the upper threshold). With equal thresholds, it classifies as a
 * `ThresholdClassifier` with the same comparison, except that it holds its state for a value equal to the thresholds.
 *
 * @tparam T_ value type, totally ordered (for floating point, a NaN value holds the state with the standard
 * comparisons)
 * @tparam Compare_ comparison of a value with the thresholds
 */
template<std::totally_ordered T_, std::relation<T_, T_> Compare_ = std::greater<T_>>
class SchmittTrigger : public ClassifierBase<T_> {
public:
    using Base = ClassifierBase<T_>;
    using typename Base::T;
    using Compare = Compare_;

    /**
     * @brief Construct a Schmitt trigger.
     *
     * @param lower_threshold_ lower threshold, below which a value switches the state (to false by default)
     * @param upper_threshold_ upper threshold, above which a value switches the state (to true by default), which must
     * be greater than or equal to the lower threshold
     * @param state_ initial state
     * @throws std::invalid_argument if the upper threshold is not greater than or equal to the lower threshold
     */
    explicit SchmittTrigger(const T& lower_threshold_, const T& upper_threshold_, const bool state_ = false);

    /**
     * @brief Classify a value, updating and returning the state \f$ c \f$, with \f$ \succ \f$ the comparison (by
     * default \f$ > \f$):
     * \f[
     *      c \leftarrow \begin{cases}
     *          \text{true} & v \succ \theta_l \wedge v \succ \theta_u \\
     *          \text{false} & \theta_l \succ v \wedge \theta_u \succ v \\
     *          c & \text{otherwise}
     *      \end{cases}
     * \f]
     *
     * @param value
     * @return bool updated state
     */
    bool classify(const T& value) override;

    /**
     * @brief Get the lower threshold \f$ \theta_l \f$.
     *
     * @return const T&
     */
    const T& lower_threshold() const;

    /**
     * @brief Get the upper threshold \f$ \theta_u \f$.
     *
     * @return const T&
     */
    const T& upper_threshold() const;

    /**
     * @brief Set the state, e.g. to reset the classifier.
     *
     * @param state_
     */
    void set_state(const bool state_);

    /**
     * @brief Get the state, i.e. the last classification or the initial state if no value has been classified.
     *
     * @return bool
     */
    bool state() const;

private:
    // Lower threshold
    T lower_threshold_;
    // Upper threshold, greater than or equal to the lower threshold
    T upper_threshold_;
    // Current classification
    bool state_;
};

/**
 * @brief Classifier over time of values that are added in time order, which classifies a time as true if it lies within
 * a run of consecutive values, each classified as true by a value classifier, lasting at least a window duration
 * \f$ \Delta \f$. Equivalently, up to the sampling, a time is true if it lies within a window of duration
 * \f$ \Delta \f$ all of whose values are true, so the true times are the union of such windows. True runs shorter than
 * the window duration are classified as false. This is a hysteresis over time, as the Schmitt trigger is over values.
 *
 * A run from a value at time \f$ t_s \f$ to one at time \f$ t_e \f$ is true over \f$ [t_s, t_e] \f$ once
 * \f$ t_e - t_s \geq \Delta \f$. The classification at a time is final once a value at or after it is false, or once
 * the run containing it lasts the window duration. Times within the last run, while it is shorter than the window
 * duration, are final only after `finalise()`, which classifies them as false.
 *
 * No values are kept, only the start of the current run and the true intervals, which are kept until removed (see
 * `remove_before()`) to bound their memory over long sequences of values.
 *
 * @tparam T_ value type, totally ordered
 * @tparam Time_ time point type
 */
template<std::totally_ordered T_, IsTimePoint Time_>
class WindowClassifier {
public:
    using T = T_;
    using Time = Time_;
    using Duration = Time::duration;

    /**
     * @brief Construct a window classifier.
     *
     * @param window_duration_ minimum duration of a true run
     * @param classifier_ classifier of each value
     * @throws std::invalid_argument if the window duration is not positive or the classifier is null
     */
    explicit WindowClassifier(const Duration window_duration_, std::unique_ptr<ClassifierBase<T>> classifier_);

    /**
     * @brief Add a value, at or after the last value added, classifying it and extending or ending the current run.
     *
     * @param time
     * @param value
     * @return bool classification of the value
     * @throws std::invalid_argument if the value is before the last value added
     * @throws std::runtime_error if the classifier is finalised
     */
    bool add(const Time time, const T& value);

    /**
     * @brief Classify a time, as true if it lies within a true run lasting at least the window duration.
     *
     * @param time
     * @return true
     * @return false
     * @throws std::runtime_error if the classification at the time is not final (see `is_final_up_to()`) or the true
     * intervals before it were removed (see `remove_before()`)
     */
    bool classify(const Time time) const;

    /**
     * @brief Finalise the classifier after the last value, so that the classification at any time is final. As at the
     * first value, runs are judged on the values added only: a last run shorter than the window duration is classified
     * as false, as are times after the last value.
     *
     */
    void finalise();

    /**
     * @brief Get the time up to which the classification is final: the last value's time if it is false or ends a run
     * lasting at least the window duration, otherwise the time of the last false value. It is the maximum time once
     * finalised, and empty while no value is false and no run has lasted the window duration.
     *
     * @return const std::optional<Time>&
     */
    const std::optional<Time>& final_up_to() const;

    /**
     * @brief Get the true intervals, sorted and disjoint, after any removed (see `remove_before()`).
     *
     * @return const std::deque<TimeInterval<Time>>&
     */
    const std::deque<TimeInterval<Time>>& intervals() const;

    /**
     * @brief Check if the classification at a time is final (see `final_up_to()`).
     *
     * @param time
     * @return true
     * @return false
     */
    bool is_final_up_to(const Time time) const;

    /**
     * @brief Remove the true intervals that end before a time, after which times before it cannot be classified.
     *
     * @param time
     */
    void remove_before(const Time time);

    /**
     * @brief Get the minimum duration of a true run.
     *
     * @return Duration
     */
    Duration window_duration() const;

private:
    // Minimum duration of a true run
    Duration window_duration_;
    // Classifier of each value
    std::unique_ptr<ClassifierBase<T>> classifier_;
    // Time of the last value added
    std::optional<Time> last_time_;
    // Time of the first value of the current true run, empty if the last value is false
    std::optional<Time> run_start_;
    // True intervals, sorted and disjoint
    std::deque<TimeInterval<Time>> intervals_;
    // Time up to which the classification is final, the maximum time once finalised
    std::optional<Time> final_up_to_;
    // Time before which the true intervals were removed
    std::optional<Time> removed_before_;
};

}

#include "cppbox/impl/classifiers.hpp"

#endif
