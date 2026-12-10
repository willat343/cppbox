#include "cppbox/classifiers.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <deque>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

TEST(classifier_base, classify) {
    std::vector<std::unique_ptr<cppbox::ClassifierBase<double>>> classifiers;
    classifiers.push_back(std::make_unique<cppbox::ThresholdClassifier<double>>(2.0));
    classifiers.push_back(std::make_unique<cppbox::SchmittTrigger<double>>(1.0, 3.0));
    // Between the Schmitt trigger thresholds when rising, only the threshold classifier switches to true
    EXPECT_TRUE(classifiers[0]->classify(2.5));
    EXPECT_FALSE(classifiers[1]->classify(2.5));
    // Above all thresholds
    EXPECT_TRUE(classifiers[0]->classify(3.5));
    EXPECT_TRUE(classifiers[1]->classify(3.5));
    // Between the Schmitt trigger thresholds when falling, only the threshold classifier switches to false
    EXPECT_FALSE(classifiers[0]->classify(1.5));
    EXPECT_TRUE(classifiers[1]->classify(1.5));
}

TEST(threshold_classifier, classify) {
    cppbox::ThresholdClassifier<double> classifier(2.0);
    EXPECT_EQ(classifier.threshold(), 2.0);
    EXPECT_FALSE(classifier.classify(-1.0));
    EXPECT_FALSE(classifier.classify(2.0));
    EXPECT_TRUE(classifier.classify(2.5));
    EXPECT_FALSE(classifier.classify(1.5));
}

TEST(threshold_classifier, classify_nan) {
    cppbox::ThresholdClassifier<double> classifier(2.0);
    EXPECT_FALSE(classifier.classify(std::numeric_limits<double>::quiet_NaN()));
}

TEST(threshold_classifier, classify_less) {
    cppbox::ThresholdClassifier<double, std::less<double>> classifier(2.0);
    EXPECT_EQ(classifier.threshold(), 2.0);
    EXPECT_TRUE(classifier.classify(-1.0));
    EXPECT_FALSE(classifier.classify(2.0));
    EXPECT_FALSE(classifier.classify(2.5));
    EXPECT_TRUE(classifier.classify(1.5));
    EXPECT_FALSE(classifier.classify(std::numeric_limits<double>::quiet_NaN()));
}

TEST(schmitt_trigger, construct) {
    const cppbox::SchmittTrigger<double> trigger(1.0, 3.0);
    EXPECT_EQ(trigger.lower_threshold(), 1.0);
    EXPECT_EQ(trigger.upper_threshold(), 3.0);
    EXPECT_FALSE(trigger.state());
    EXPECT_TRUE(cppbox::SchmittTrigger<double>(1.0, 3.0, true).state());
    EXPECT_NO_THROW(cppbox::SchmittTrigger<double>(2.0, 2.0));
    EXPECT_THROW(cppbox::SchmittTrigger<double>(3.0, 1.0), std::invalid_argument);
    EXPECT_THROW(cppbox::SchmittTrigger<double>(std::numeric_limits<double>::quiet_NaN(), 1.0), std::invalid_argument);
    EXPECT_THROW((cppbox::SchmittTrigger<double, std::less<double>>(3.0, 1.0)), std::invalid_argument);
}

TEST(schmitt_trigger, classify) {
    cppbox::SchmittTrigger<double> trigger(1.0, 3.0);
    // Rising through the band holds false until above the upper threshold
    EXPECT_FALSE(trigger.classify(0.0));
    EXPECT_FALSE(trigger.classify(2.0));
    EXPECT_FALSE(trigger.classify(3.0));
    EXPECT_TRUE(trigger.classify(3.5));
    EXPECT_TRUE(trigger.state());
    // Falling through the band holds true until below the lower threshold
    EXPECT_TRUE(trigger.classify(2.0));
    EXPECT_TRUE(trigger.classify(1.0));
    EXPECT_FALSE(trigger.classify(0.5));
    EXPECT_FALSE(trigger.state());
    // Values within the band hold the state
    EXPECT_FALSE(trigger.classify(2.0));
}

TEST(schmitt_trigger, classify_less) {
    cppbox::SchmittTrigger<double, std::less<double>> trigger(1.0, 3.0);
    // Falling through the band holds false until below the lower threshold
    EXPECT_FALSE(trigger.classify(4.0));
    EXPECT_FALSE(trigger.classify(2.0));
    EXPECT_FALSE(trigger.classify(1.0));
    EXPECT_TRUE(trigger.classify(0.5));
    // Rising through the band holds true until above the upper threshold
    EXPECT_TRUE(trigger.classify(2.0));
    EXPECT_TRUE(trigger.classify(3.0));
    EXPECT_FALSE(trigger.classify(3.5));
    EXPECT_FALSE(trigger.classify(std::numeric_limits<double>::quiet_NaN()));
}

TEST(schmitt_trigger, classify_equal_thresholds) {
    cppbox::SchmittTrigger<double> trigger(2.0, 2.0);
    EXPECT_FALSE(trigger.classify(2.0));
    EXPECT_TRUE(trigger.classify(2.5));
    EXPECT_TRUE(trigger.classify(2.0));
    EXPECT_FALSE(trigger.classify(1.5));
}

TEST(schmitt_trigger, classify_nan) {
    cppbox::SchmittTrigger<double> trigger(1.0, 3.0, true);
    EXPECT_TRUE(trigger.classify(std::numeric_limits<double>::quiet_NaN()));
    trigger.set_state(false);
    EXPECT_FALSE(trigger.classify(std::numeric_limits<double>::quiet_NaN()));
}

TEST(schmitt_trigger, set_state) {
    cppbox::SchmittTrigger<int> trigger(1, 3);
    trigger.set_state(true);
    EXPECT_TRUE(trigger.state());
    EXPECT_TRUE(trigger.classify(2));
    trigger.set_state(false);
    EXPECT_FALSE(trigger.classify(2));
}

/**
 * @brief Add the test values every millisecond from 0 ms up to a time, 5 from 0 to 14 ms (14 ms long), 20 to 25 ms
 * (5 ms long) and from 28 ms on, and 0 otherwise, returning their classifications.
 *
 * @param classifier
 * @param last last time [ms]
 * @return std::vector<bool>
 */
std::vector<bool> add_window_classifier_values(
        cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point>& classifier, const int last = 40) {
    const std::chrono::steady_clock::time_point start;
    std::vector<bool> classifications;
    for (int milliseconds = 0; milliseconds <= last; ++milliseconds) {
        const bool high = milliseconds <= 14 || (milliseconds >= 20 && milliseconds <= 25) || milliseconds >= 28;
        classifications.push_back(classifier.add(start + std::chrono::milliseconds(milliseconds), high ? 5.0 : 0.0));
    }
    return classifications;
}

TEST(window_classifier, construct) {
    EXPECT_THROW((cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point>(std::chrono::milliseconds(0),
                         std::make_unique<cppbox::ThresholdClassifier<double>>(1.0))),
            std::invalid_argument);
    EXPECT_THROW((cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point>(std::chrono::milliseconds(10),
                         nullptr)),
            std::invalid_argument);
    const cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> classifier{
            std::chrono::milliseconds(10), std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    EXPECT_EQ(classifier.window_duration(), std::chrono::milliseconds(10));
    EXPECT_FALSE(classifier.final_up_to());
    EXPECT_TRUE(classifier.intervals().empty());
}

TEST(window_classifier, add_in_time_order) {
    const std::chrono::steady_clock::time_point start;
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> classifier{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    classifier.add(start + std::chrono::milliseconds(5), 0.0);
    EXPECT_NO_THROW(classifier.add(start + std::chrono::milliseconds(5), 0.0));
    EXPECT_THROW(classifier.add(start + std::chrono::milliseconds(4), 0.0), std::invalid_argument);
}

TEST(window_classifier, add_classifies_values) {
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> classifier{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    const std::vector<bool> classifications = add_window_classifier_values(classifier);
    EXPECT_TRUE(classifications[14]);
    EXPECT_FALSE(classifications[15]);
    EXPECT_TRUE(classifications[20]);
    EXPECT_FALSE(classifications[26]);
}

TEST(window_classifier, runs_lasting_the_window) {
    const std::chrono::steady_clock::time_point start;
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> classifier{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    add_window_classifier_values(classifier);
    // The 14 ms and 12 ms runs are true over their whole duration, the 5 ms run is not
    using Interval = cppbox::TimeInterval<std::chrono::steady_clock::time_point>;
    EXPECT_EQ(classifier.intervals(),
            (std::deque<Interval>{Interval{start + std::chrono::milliseconds(0), start + std::chrono::milliseconds(14)},
                    Interval{start + std::chrono::milliseconds(28), start + std::chrono::milliseconds(40)}}));
    EXPECT_TRUE(classifier.classify(start + std::chrono::milliseconds(0)));
    EXPECT_TRUE(classifier.classify(start + std::chrono::milliseconds(14)));
    EXPECT_FALSE(classifier.classify(start + std::chrono::milliseconds(15)));
    EXPECT_FALSE(classifier.classify(start + std::chrono::milliseconds(22)));
    EXPECT_TRUE(classifier.classify(start + std::chrono::milliseconds(28)));
}

TEST(window_classifier, final_up_to) {
    const std::chrono::steady_clock::time_point start;
    // Final up to the last value once its run lasts the window duration
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> classifier{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    add_window_classifier_values(classifier);
    EXPECT_EQ(classifier.final_up_to(), start + std::chrono::milliseconds(40));
    // Final up to the last false value within a run shorter than the window duration
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> shorter{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    add_window_classifier_values(shorter, 33);
    EXPECT_EQ(shorter.final_up_to(), start + std::chrono::milliseconds(27));
    EXPECT_FALSE(shorter.is_final_up_to(start + std::chrono::milliseconds(28)));
    EXPECT_FALSE(shorter.classify(start + std::chrono::milliseconds(25)));
    EXPECT_THROW(shorter.classify(start + std::chrono::milliseconds(28)), std::runtime_error);
    // Not final before any false value or run lasting the window duration
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> first{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    add_window_classifier_values(first, 9);
    EXPECT_FALSE(first.final_up_to());
}

TEST(window_classifier, finalise) {
    const std::chrono::steady_clock::time_point start;
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> classifier{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    add_window_classifier_values(classifier, 33);
    classifier.finalise();
    EXPECT_TRUE(classifier.is_final_up_to(start + std::chrono::milliseconds(50)));
    EXPECT_FALSE(classifier.classify(start + std::chrono::milliseconds(30)));
    EXPECT_FALSE(classifier.classify(start + std::chrono::milliseconds(50)));
    EXPECT_THROW(classifier.add(start + std::chrono::milliseconds(34), 5.0), std::runtime_error);
    // After a last run lasting the window duration, times after the last value are false
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> lasting{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    add_window_classifier_values(lasting);
    lasting.finalise();
    EXPECT_TRUE(lasting.classify(start + std::chrono::milliseconds(40)));
    EXPECT_FALSE(lasting.classify(start + std::chrono::milliseconds(41)));
}

TEST(window_classifier, remove_before) {
    const std::chrono::steady_clock::time_point start;
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> classifier{std::chrono::milliseconds(10),
            std::make_unique<cppbox::ThresholdClassifier<double>>(1.0)};
    add_window_classifier_values(classifier);
    classifier.remove_before(start + std::chrono::milliseconds(16));
    ASSERT_EQ(classifier.intervals().size(), 1);
    EXPECT_EQ(classifier.intervals().front().start(), start + std::chrono::milliseconds(28));
    EXPECT_THROW(classifier.classify(start + std::chrono::milliseconds(14)), std::runtime_error);
    EXPECT_FALSE(classifier.classify(start + std::chrono::milliseconds(16)));
    EXPECT_TRUE(classifier.classify(start + std::chrono::milliseconds(30)));
    // An earlier removal does not allow classifying before the later one
    classifier.remove_before(start + std::chrono::milliseconds(10));
    EXPECT_THROW(classifier.classify(start + std::chrono::milliseconds(14)), std::runtime_error);
}

TEST(window_classifier, schmitt_trigger) {
    const std::chrono::steady_clock::time_point start;
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> trigger_classifier{
            std::chrono::milliseconds(10), std::make_unique<cppbox::SchmittTrigger<double>>(1.0, 3.0)};
    cppbox::WindowClassifier<double, std::chrono::steady_clock::time_point> threshold_classifier{
            std::chrono::milliseconds(10), std::make_unique<cppbox::ThresholdClassifier<double>>(3.0)};
    // Values every millisecond: 4 from 0 to 4 ms, 2 to 14 ms, 0 at 15 ms, 2 to 29 ms and 4 from 30 to 45 ms
    for (int milliseconds = 0; milliseconds <= 45; ++milliseconds) {
        const double value = milliseconds <= 4    ? 4.0
                             : milliseconds <= 14 ? 2.0
                             : milliseconds == 15 ? 0.0
                             : milliseconds <= 29 ? 2.0
                                                  : 4.0;
        trigger_classifier.add(start + std::chrono::milliseconds(milliseconds), value);
        threshold_classifier.add(start + std::chrono::milliseconds(milliseconds), value);
    }
    // The Schmitt trigger holds the values of 2 true after 4 and false after 0, so its first run lasts 14 ms, whereas
    // the threshold classifier's first run lasts only 4 ms
    using Interval = cppbox::TimeInterval<std::chrono::steady_clock::time_point>;
    EXPECT_EQ(trigger_classifier.intervals(),
            (std::deque<Interval>{Interval{start, start + std::chrono::milliseconds(14)},
                    Interval{start + std::chrono::milliseconds(30), start + std::chrono::milliseconds(45)}}));
    EXPECT_EQ(threshold_classifier.intervals(), (std::deque<Interval>{Interval{start + std::chrono::milliseconds(30),
                                                        start + std::chrono::milliseconds(45)}}));
    EXPECT_TRUE(trigger_classifier.classify(start + std::chrono::milliseconds(10)));
    EXPECT_FALSE(trigger_classifier.classify(start + std::chrono::milliseconds(20)));
    EXPECT_FALSE(threshold_classifier.classify(start + std::chrono::milliseconds(2)));
}
