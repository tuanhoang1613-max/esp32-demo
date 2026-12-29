#include <ValveMath.h>
#include <unity.h>

using namespace valve;

static const FeedbackConfig FB_1_5V = {33.0f, 10.0f, 1.0f, 5.0f, 0.0f, 600.0f};
static const FeedbackConfig FB_0_10V = {33.0f, 10.0f, 0.0f, 10.0f, 0.0f, 600.0f};

void setUp() {}
void tearDown() {}

void test_volts_to_code() {
  uint16_t code = 1;
  TEST_ASSERT_TRUE(voltsToCode(0.0f, 5.0f, 5.0f, code));
  TEST_ASSERT_EQUAL_UINT16(0, code);
  TEST_ASSERT_TRUE(voltsToCode(2.5f, 5.0f, 5.0f, code));
  TEST_ASSERT_EQUAL_UINT16(2048, code);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.5f, codeToVolts(code, 5.0f));
  TEST_ASSERT_TRUE(voltsToCode(5.0f, 5.0f, 5.0f, code));
  TEST_ASSERT_EQUAL_UINT16(4095, code);
}

void test_rejects_out_of_range_volts() {
  uint16_t code = 7;
  TEST_ASSERT_FALSE(voltsToCode(-0.1f, 5.0f, 5.0f, code));
  TEST_ASSERT_FALSE(voltsToCode(5.1f, 5.0f, 5.0f, code));
  TEST_ASSERT_FALSE(voltsToCode(5.1f, 5.3f, 5.0f, code));
  TEST_ASSERT_FALSE(voltsToCode(4.8f, 4.7f, 5.0f, code));
  TEST_ASSERT_FALSE(voltsToCode(NAN, 5.0f, 5.0f, code));
  TEST_ASSERT_EQUAL_UINT16(7, code);
}

void test_feedback_conversion() {
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 4.3f, pinToFeedback(1.0f, FB_1_5V));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, feedbackToPressure(1.0f, FB_1_5V));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 300.0f, feedbackToPressure(3.0f, FB_1_5V));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 600.0f, feedbackToPressure(5.0f, FB_1_5V));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 300.0f, feedbackToPressure(5.0f, FB_0_10V));
}

void test_broken_wire_detection() {
  // ADC ESP32 báo ~142mV khi chân ở 0V.
  TEST_ASSERT_FALSE(feedbackOk(pinToFeedback(0.142f, FB_1_5V), FB_1_5V));
  TEST_ASSERT_TRUE(feedbackOk(0.95f, FB_1_5V));
  TEST_ASSERT_TRUE(feedbackOk(0.0f, FB_0_10V));
}

void test_parse_number() {
  float v = 0;
  TEST_ASSERT_TRUE(parseNumber("12.5", v));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 12.5f, v);
  TEST_ASSERT_FALSE(parseNumber("", v));
  TEST_ASSERT_FALSE(parseNumber("12abc", v));
  TEST_ASSERT_FALSE(parseNumber("nan", v));
  TEST_ASSERT_FALSE(parseNumber("inf", v));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_volts_to_code);
  RUN_TEST(test_rejects_out_of_range_volts);
  RUN_TEST(test_feedback_conversion);
  RUN_TEST(test_broken_wire_detection);
  RUN_TEST(test_parse_number);
  return UNITY_END();
}
