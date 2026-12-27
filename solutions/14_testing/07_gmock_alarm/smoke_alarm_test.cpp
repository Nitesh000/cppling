// gmock_alarm: solution

#include "smoke_alarm.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>

using testing::_;
using testing::InSequence;
using testing::Return;
using testing::StrictMock;

class MockSiren : public Siren {
public:
    MOCK_METHOD(void, on, (), (override));
    MOCK_METHOD(void, off, (), (override));
};

class MockPhone : public Phone {
public:
    // The `override` makes the compiler compare the signature with the interface.
    MOCK_METHOD(bool, call, (const std::string& number, const std::string& message), (override));
};

class SmokeAlarmTest : public testing::Test {
protected:
    void smoke(int value, int times) {
        for (int i = 0; i < times; ++i) alarm.measured(value);
    }

    // The normal alarm, for tests that are about something else.
    void expect_one_alarm() {
        EXPECT_CALL(siren, on());
        EXPECT_CALL(phone, call(_, _)).WillOnce(Return(true));
    }

    StrictMock<MockSiren> siren;
    StrictMock<MockPhone> phone;
    SmokeAlarm alarm{siren, phone, "Main Street 5"};
};

TEST_F(SmokeAlarmTest, StaysQuietWithoutSmoke) {
    smoke(10, 20);
}

TEST_F(SmokeAlarmTest, StaysQuietAtTheLimit) {
    smoke(50, 20);
}

TEST_F(SmokeAlarmTest, StaysQuietAfterTwoValues) {
    smoke(51, 2);
}

TEST_F(SmokeAlarmTest, StaysQuietWhenTheSmokeIsNotInARow) {
    // Burnt toast: two values, a break, two values.
    smoke(80, 2);
    smoke(50, 1);
    smoke(80, 2);
}

TEST_F(SmokeAlarmTest, RaisesTheAlarmAtTheThirdValue) {
    // Only this test is strict about number and message. If the text changes one
    // day, one test has to change and not all of them.
    EXPECT_CALL(siren, on());
    EXPECT_CALL(phone, call("112", "fire at Main Street 5")).WillOnce(Return(true));
    smoke(51, 3);
}

TEST_F(SmokeAlarmTest, DoesNotRepeatItselfDuringAnAlarm) {
    // EXPECT_CALL without Times means exactly once.
    expect_one_alarm();
    smoke(80, 10);
    smoke(0, 1);
    smoke(80, 10);
}

TEST_F(SmokeAlarmTest, CallsAgainUntilSomebodyAnswers) {
    EXPECT_CALL(siren, on());
    EXPECT_CALL(phone, call(_, _)).WillOnce(Return(false)).WillOnce(Return(true));
    smoke(80, 3);
}

TEST_F(SmokeAlarmTest, GivesUpAfterThreeCalls) {
    EXPECT_CALL(siren, on());
    EXPECT_CALL(phone, call(_, _)).Times(3).WillRepeatedly(Return(false));
    smoke(80, 3);
}

TEST_F(SmokeAlarmTest, ResetSwitchesTheSirenOffAndStartsAgain) {
    // InSequence: the calls must come in exactly this order. Use it only where the
    // order is part of the promise.
    InSequence in_order;
    expect_one_alarm();
    EXPECT_CALL(siren, off());
    expect_one_alarm();
    smoke(80, 3);
    alarm.reset();
    smoke(80, 3);
}

TEST_F(SmokeAlarmTest, ResetForgetsTheCount) {
    smoke(80, 2);
    alarm.reset();  // no alarm yet, so the siren isn't touched
    smoke(80, 2);
}
