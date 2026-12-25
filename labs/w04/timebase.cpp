#include <cmath>
#include <iostream>
#include <stdexcept>

double timestamp_to_seconds(
    long long timestamp,
    long long time_base_num,
    long long time_base_den
) {
    if (time_base_num <= 0 || time_base_den <= 0) {
        throw std::invalid_argument("invalid time_base");
    }

    // 先转换为浮点数，避免整数除法截断。
    const long double seconds =
        static_cast<long double>(timestamp) *
        static_cast<long double>(time_base_num) /
        static_cast<long double>(time_base_den);

    return static_cast<double>(seconds);
}

bool expect_near(
    const char* name,
    double actual,
    double expected
) {
    const bool passed =
        std::isfinite(actual) &&
        std::abs(actual - expected) < 1e-9;

    std::cout << name << "_actual=" << actual << '\n';
    std::cout << name << "_expected=" << expected << '\n';
    std::cout << name << "_status="
              << (passed ? "PASS" : "FAIL") << '\n';

    return passed;
}

int main() {
    bool all_passed = true;

    // Test 1: 180000 * 1/90000 = 2 seconds
    const double basic =
        timestamp_to_seconds(180000, 1, 90000);

    all_passed &= expect_near(
        "basic_seconds", basic, 2.0
    );

    // Test 2: same instant with another time_base
    const double alternate =
        timestamp_to_seconds(2000, 1, 1000);

    all_passed &= expect_near(
        "alternate_seconds", alternate, 2.0
    );

    all_passed &= expect_near(
        "same_instant_difference",
        basic - alternate,
        0.0
    );

    // Test 3: 48000 audio samples / 48000 Hz
    const double audio =
        timestamp_to_seconds(48000, 1, 48000);

    all_passed &= expect_near(
        "audio_seconds", audio, 1.0
    );

    // Test 4: negative timestamps are valid
    const double negative =
        timestamp_to_seconds(-90000, 1, 90000);

    all_passed &= expect_near(
        "negative_seconds", negative, -1.0
    );

    // Test 5: invalid denominator must be rejected
    bool invalid_rejected = false;

    try {
        (void)timestamp_to_seconds(1, 1, 0);
    } catch (const std::invalid_argument&) {
        invalid_rejected = true;
    }

    std::cout << "invalid_denominator_status="
              << (invalid_rejected ? "PASS" : "FAIL")
              << '\n';

    all_passed &= invalid_rejected;

    std::cout << "FINAL_RESULT="
              << (all_passed ? "PASS" : "FAIL")
              << '\n';

    return all_passed ? 0 : 1;
}
