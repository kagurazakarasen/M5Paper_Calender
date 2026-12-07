#include <cassert>
#include "calendar.h"

int main() {
    assert(calendar::isLeapYear(2000));
    assert(!calendar::isLeapYear(1900));
    assert(calendar::daysInMonth(2024, 2) == 29);
    assert(calendar::daysInMonth(2025, 2) == 28);
    assert(calendar::daysInMonth(2026, 13) == 0);
    assert(calendar::weekday(2026, 12, 1) == 2);
    assert(calendar::weekday(2027, 1, 1) == 5);
    assert(calendar::weekday(2024, 9, 1) == 0);
    assert(calendar::weekday(2025, 3, 1) == 6);
    assert(calendar::weekday(2025, 2, 29) == -1);
}