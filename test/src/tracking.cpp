#include "cppbox/tracking.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <vector>

template<typename Element, cppbox::IsTimePoint Time>
void update_and_check(cppbox::Tracking<Element, Time>& tracking, const Time time, const Element& element) {
    using Duration = Time::duration;
    tracking.update(time, element);
    EXPECT_EQ(tracking.at(time), element);
    Time at_time;
    EXPECT_EQ(tracking.at(time, at_time), element);
    EXPECT_EQ(at_time, time);
    EXPECT_EQ(tracking.at_time(time), time);
    EXPECT_EQ(tracking.last(), element);
    EXPECT_EQ(tracking.last_time(), time);
    EXPECT_TRUE(tracking.has_tracking_at(time));
    EXPECT_TRUE(tracking.has_tracking_at(time + Duration(1)));
}

TEST(binary_tracking, updates) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryTracking<Time> tracking;
    Time start{Duration(0)};
    EXPECT_ANY_THROW(tracking.at(start));
    EXPECT_ANY_THROW(tracking.at_time(start));
    EXPECT_ANY_THROW(tracking.last());
    EXPECT_ANY_THROW(tracking.last_time());
    EXPECT_ANY_THROW(tracking.equal_since_time());
    EXPECT_FALSE(tracking.has_tracking_at(start));
    update_and_check(tracking, start, true);
    EXPECT_EQ(tracking.equal_since_time(), start);
    update_and_check(tracking, start + Duration(1), true);
    EXPECT_EQ(tracking.equal_since_time(), start);
    update_and_check(tracking, start + Duration(2), false);
    EXPECT_EQ(tracking.equal_since_time(), start + Duration(2));
    update_and_check(tracking, start + Duration(3), false);
    EXPECT_EQ(tracking.equal_since_time(), start + Duration(2));
    update_and_check(tracking, start + Duration(4), false);
    EXPECT_EQ(tracking.equal_since_time(), start + Duration(2));
    update_and_check(tracking, start + Duration(5), true);
    EXPECT_EQ(tracking.equal_since_time(), start + Duration(5));
    update_and_check(tracking, start + Duration(6), false);
    EXPECT_EQ(tracking.equal_since_time(), start + Duration(6));
    update_and_check(tracking, start + Duration(7), true);
    EXPECT_EQ(tracking.equal_since_time(), start + Duration(7));
    update_and_check(tracking, start + Duration(9), false);
    EXPECT_EQ(tracking.equal_since_time(), start + Duration(9));
    EXPECT_EQ(tracking.at(start + Duration(8)), true);
    EXPECT_EQ(tracking.at(start + Duration(9)), false);
    EXPECT_FALSE(tracking.has_tracking_at(start - Duration(1)));
    EXPECT_EQ(tracking.at_time_interval(start), cppbox::TimeInterval<Time>(start, start + Duration(1)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(1)), cppbox::TimeInterval<Time>(start, start + Duration(1)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(2)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(3)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(4)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(5)),
            cppbox::TimeInterval<Time>(start + Duration(5), start + Duration(5)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(6)),
            cppbox::TimeInterval<Time>(start + Duration(6), start + Duration(6)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(7)),
            cppbox::TimeInterval<Time>(start + Duration(7), start + Duration(7)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(8)),
            cppbox::TimeInterval<Time>(start + Duration(7), start + Duration(7)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(9)),
            cppbox::TimeInterval<Time>(start + Duration(9), start + Duration(9)));
}

TEST(binary_tracking, triple_update_time_interval_permutation_0) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryTracking<Time> tracking;
    Time start{Duration(0)};
    EXPECT_ANY_THROW(tracking.at_time_interval(start));
    update_and_check(tracking, start, true);
    update_and_check(tracking, start + Duration(2), true);
    update_and_check(tracking, start + Duration(4), true);
    EXPECT_EQ(tracking.at_time_interval(start), cppbox::TimeInterval<Time>(start, start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(1)), cppbox::TimeInterval<Time>(start, start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(2)), cppbox::TimeInterval<Time>(start, start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(3)), cppbox::TimeInterval<Time>(start, start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(4)), cppbox::TimeInterval<Time>(start, start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(5)), cppbox::TimeInterval<Time>(start, start + Duration(4)));
}

TEST(binary_tracking, triple_update_time_interval_permutation_1) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryTracking<Time> tracking;
    Time start{Duration(0)};
    EXPECT_ANY_THROW(tracking.at_time_interval(start));
    update_and_check(tracking, start, true);
    update_and_check(tracking, start + Duration(2), true);
    update_and_check(tracking, start + Duration(4), false);
    EXPECT_EQ(tracking.at_time_interval(start), cppbox::TimeInterval<Time>(start, start + Duration(2)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(1)), cppbox::TimeInterval<Time>(start, start + Duration(2)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(2)), cppbox::TimeInterval<Time>(start, start + Duration(2)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(3)), cppbox::TimeInterval<Time>(start, start + Duration(2)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(4)),
            cppbox::TimeInterval<Time>(start + Duration(4), start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(5)),
            cppbox::TimeInterval<Time>(start + Duration(4), start + Duration(4)));
}

TEST(binary_tracking, triple_update_time_interval_permutation_2) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryTracking<Time> tracking;
    Time start{Duration(0)};
    EXPECT_ANY_THROW(tracking.at_time_interval(start));
    update_and_check(tracking, start, true);
    update_and_check(tracking, start + Duration(2), false);
    update_and_check(tracking, start + Duration(4), true);
    EXPECT_EQ(tracking.at_time_interval(start), cppbox::TimeInterval<Time>(start, start));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(1)), cppbox::TimeInterval<Time>(start, start));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(2)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(2)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(3)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(2)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(4)),
            cppbox::TimeInterval<Time>(start + Duration(4), start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(5)),
            cppbox::TimeInterval<Time>(start + Duration(4), start + Duration(4)));
}

TEST(binary_tracking, triple_update_time_interval_permutation_3) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryTracking<Time> tracking;
    Time start{Duration(0)};
    EXPECT_ANY_THROW(tracking.at_time_interval(start));
    update_and_check(tracking, start, false);
    update_and_check(tracking, start + Duration(2), true);
    update_and_check(tracking, start + Duration(4), true);
    EXPECT_EQ(tracking.at_time_interval(start), cppbox::TimeInterval<Time>(start, start));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(1)), cppbox::TimeInterval<Time>(start, start));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(2)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(3)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(4)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(4)));
    EXPECT_EQ(tracking.at_time_interval(start + Duration(5)),
            cppbox::TimeInterval<Time>(start + Duration(2), start + Duration(4)));
}

TEST(binary_multi_tracking, updates) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryMultiTracking<Time> multi_tracking;
    Time start{Duration(0)};
    EXPECT_TRUE(multi_tracking.is_synchronised());
    EXPECT_FALSE(multi_tracking.is_synchronised_to(start));
    multi_tracking.update(start, {{"a", true}, {"b", false}});
    EXPECT_TRUE(multi_tracking.has_tracking("a"));
    EXPECT_TRUE(multi_tracking.has_tracking("b"));
    EXPECT_TRUE(multi_tracking.is_synchronised());
    EXPECT_TRUE(multi_tracking.is_synchronised_to(start));
    EXPECT_EQ(multi_tracking.synchronisation_time(), start);
    multi_tracking.update(start + Duration(1), "a", false);
    EXPECT_FALSE(multi_tracking.is_synchronised());
    EXPECT_FALSE(multi_tracking.is_synchronised_to(start));
    EXPECT_FALSE(multi_tracking.is_synchronised_to(start + Duration(1)));
    EXPECT_ANY_THROW(multi_tracking.synchronisation_time());
    multi_tracking.update(start + Duration(1), "b", false);
    EXPECT_TRUE(multi_tracking.is_synchronised());
    EXPECT_FALSE(multi_tracking.is_synchronised_to(start));
    EXPECT_TRUE(multi_tracking.is_synchronised_to(start + Duration(1)));
    EXPECT_EQ(multi_tracking.synchronisation_time(), start + Duration(1));
    multi_tracking.update(start + Duration(2), {{"a", true}, {"b", false}});
    EXPECT_TRUE(multi_tracking.is_synchronised());
    EXPECT_FALSE(multi_tracking.is_synchronised_to(start));
    EXPECT_FALSE(multi_tracking.is_synchronised_to(start + Duration(1)));
    EXPECT_TRUE(multi_tracking.is_synchronised_to(start + Duration(2)));
    EXPECT_EQ(multi_tracking.synchronisation_time(), start + Duration(2));
}

TEST(binary_tracking, changed_last_and_is_updated_once) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryTracking<Time> tracking;
    Time start{Duration(0)};
    tracking.update(start, true);
    EXPECT_TRUE(tracking.is_updated_once());
    EXPECT_TRUE(tracking.changed_last());
    tracking.update(start + Duration(1), true);
    EXPECT_FALSE(tracking.is_updated_once());
    EXPECT_FALSE(tracking.changed_last());
    tracking.update(start + Duration(2), false);
    EXPECT_TRUE(tracking.changed_last());
    tracking.update(start + Duration(3), false);
    EXPECT_FALSE(tracking.changed_last());
}

TEST(binary_tracking, first_and_previous_and_next) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryTracking<Time> tracking;
    Time start{Duration(0)};
    EXPECT_ANY_THROW(tracking.first());
    EXPECT_ANY_THROW(tracking.first_time());
    EXPECT_ANY_THROW(tracking.previous());
    EXPECT_ANY_THROW(tracking.previous_time());

    tracking.update(start, true);
    EXPECT_EQ(tracking.first(), true);
    EXPECT_EQ(tracking.first_time(), start);
    Time first_update_time;
    EXPECT_EQ(tracking.first(first_update_time), true);
    EXPECT_EQ(first_update_time, start);
    EXPECT_ANY_THROW(tracking.previous());
    EXPECT_ANY_THROW(tracking.previous_time());

    tracking.update(start + Duration(2), false);
    EXPECT_EQ(tracking.first(), true);
    EXPECT_EQ(tracking.first_time(), start);
    EXPECT_EQ(tracking.previous(), true);
    EXPECT_EQ(tracking.previous_time(), start);

    EXPECT_EQ(tracking.next(start), false);
    EXPECT_EQ(tracking.next_time(start), start + Duration(2));
    Time next_update_time;
    EXPECT_EQ(tracking.next(start, next_update_time), false);
    EXPECT_EQ(next_update_time, start + Duration(2));
}

TEST(binary_tracking, last_or_default) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryTracking<Time> tracking;
    EXPECT_EQ(tracking.last_or(true), true);
    EXPECT_EQ(tracking.last_or(false), false);
    Time start{Duration(0)};
    tracking.update(start, false);
    EXPECT_EQ(tracking.last_or(true), false);
}

TEST(binary_multi_tracking, tracking_accessors_and_last_synchronised) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryMultiTracking<Time> multi_tracking;
    Time start{Duration(0)};
    EXPECT_ANY_THROW(multi_tracking.last_synchronised());
    multi_tracking.update(start, {{"a", true}, {"b", false}});
    EXPECT_EQ(multi_tracking.tracking("a").last(), true);
    EXPECT_EQ(multi_tracking.trackings().size(), 2u);
    const auto last_synchronised = multi_tracking.last_synchronised();
    EXPECT_EQ(last_synchronised.at("a"), true);
    EXPECT_EQ(last_synchronised.at("b"), false);
}

TEST(binary_multi_tracking, update_all_with_same_element) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    cppbox::BinaryMultiTracking<Time> multi_tracking;
    Time start{Duration(0)};
    multi_tracking.update(start, {{"a", true}, {"b", false}});
    multi_tracking.update(start + Duration(1), true);
    EXPECT_TRUE(multi_tracking.is_synchronised());
    EXPECT_EQ(multi_tracking.tracking("a").last(), true);
    EXPECT_EQ(multi_tracking.tracking("b").last(), true);
    EXPECT_EQ(multi_tracking.synchronisation_time(), start + Duration(1));
}

TEST(binary_tracking, intervals_of) {
    using Time = std::chrono::steady_clock::time_point;
    using Duration = Time::duration;
    using Interval = cppbox::TimeInterval<Time>;
    cppbox::BinaryTracking<Time> tracking;
    EXPECT_TRUE(tracking.intervals_of(true, Interval(Time{Duration(0)}, Time{Duration(10)})).empty());
    // Runs of true over [0, 2], [5, 5] and [7, 8], and of false over [3, 4] and [6, 6]
    for (const bool element : {true, true, true, false, false, true, false, true, true}) {
        tracking.update(tracking.empty() ? Time{Duration(0)} : tracking.last_time() + Duration(1), element);
    }
    EXPECT_EQ(tracking.intervals_of(true, Interval(Time{Duration(0)}, Time{Duration(10)})),
            (std::vector<Interval>{Interval(Time{Duration(0)}, Time{Duration(2)}),
                    Interval(Time{Duration(5)}, Time{Duration(5)}), Interval(Time{Duration(7)}, Time{Duration(8)})}));
    EXPECT_EQ(tracking.intervals_of(false, Interval(Time{Duration(0)}, Time{Duration(10)})),
            (std::vector<Interval>{Interval(Time{Duration(3)}, Time{Duration(4)}),
                    Interval(Time{Duration(6)}, Time{Duration(6)})}));
    // Intersected with the interval, from within a run to within another
    EXPECT_EQ(tracking.intervals_of(true, Interval(Time{Duration(1)}, Time{Duration(7)})),
            (std::vector<Interval>{Interval(Time{Duration(1)}, Time{Duration(2)}),
                    Interval(Time{Duration(5)}, Time{Duration(5)}), Interval(Time{Duration(7)}, Time{Duration(7)})}));
    // Within a run, between its first and last updates
    EXPECT_EQ(tracking.intervals_of(true, Interval(Time{Duration(0)}, Time{Duration(1)})),
            (std::vector<Interval>{Interval(Time{Duration(0)}, Time{Duration(1)})}));
    // None within a run of the other element, and the last run up to its last update
    EXPECT_TRUE(tracking.intervals_of(true, Interval(Time{Duration(3)}, Time{Duration(4)})).empty());
    EXPECT_EQ(tracking.intervals_of(true, Interval(Time{Duration(8)}, Time{Duration(20)})),
            (std::vector<Interval>{Interval(Time{Duration(8)}, Time{Duration(8)})}));
}
