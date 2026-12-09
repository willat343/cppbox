#ifndef CPPBOX_CLASSIFIERS_HPP
#define CPPBOX_CLASSIFIERS_HPP

#include <concepts>
#include <functional>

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

}

#include "cppbox/impl/classifiers.hpp"

#endif
