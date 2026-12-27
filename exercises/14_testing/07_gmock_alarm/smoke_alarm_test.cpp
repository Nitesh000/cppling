// gmock_alarm: Mocks
//
// A smoke alarm returns nothing. What it does is *call* others: a siren and a phone.
// To test that, we give it a fake siren that knows which calls to expect.
// GoogleMock, a part of GoogleTest, writes such classes for you:
//
//     class MockDoor : public Door {
//     public:
//         MOCK_METHOD(void, close, (), (override));
//         MOCK_METHOD(bool, open, (int code), (override));    // result, name, (parameters)
//     };
//
// In the test you say what you expect *before* the code runs. GoogleMock checks it
// when the mock is destroyed at the end of the test:
//
//     EXPECT_CALL(door, close());                          // exactly once
//     EXPECT_CALL(door, close()).Times(0);                 // never
//     EXPECT_CALL(door, open(42)).WillOnce(Return(false))  // first call: false
//                                .WillOnce(Return(true));  // second call: true. A third is an error
//     EXPECT_CALL(door, open(_)).WillRepeatedly(Return(true));   // any argument, any number
//
// StrictMock<MockDoor> also fails for every call that you did *not* expect.
//
// Don't mock everything. Tests full of mocks repeat the code line by line and break
// with every change. Mocks are good for calls that matter to the outside world.
// Calling the fire brigade is one of them.
//
// YOUR TASK: complete MockPhone, and test every rule in smoke_alarm.hpp.
//
// Check it:  ./cppling check gmock_alarm
// Stuck?     ./cppling hint gmock_alarm

#include "smoke_alarm.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>

using testing::_;
using testing::Return;
using testing::StrictMock;

class MockSiren : public Siren {
public:
    MOCK_METHOD(void, on, (), (override));
    MOCK_METHOD(void, off, (), (override));
};

class MockPhone : public Phone {
public:
    // TODO: replace this with a MOCK_METHOD
    bool call(const std::string&, const std::string&) override { return true; }
};

class SmokeAlarmTest : public testing::Test {
protected:
    void smoke(int value, int times) {
        for (int i = 0; i < times; ++i) alarm.measured(value);
    }

    StrictMock<MockSiren> siren;
    StrictMock<MockPhone> phone;
    SmokeAlarm alarm{siren, phone, "Main Street 5"};
};

TEST_F(SmokeAlarmTest, StaysQuietWithoutSmoke) {
    // Strict mocks: any call would fail this test.
    smoke(10, 20);
}

TEST_F(SmokeAlarmTest, SwitchesTheSirenOn) {
    EXPECT_CALL(siren, on());
    smoke(80, 3);
}

// TODO: the phone, and the other rules
