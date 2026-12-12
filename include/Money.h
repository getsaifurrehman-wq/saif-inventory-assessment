#ifndef MONEY_H
#define MONEY_H

#include <cstdint>
#include <string>

class Money {
public:
    // Price ko major.minor (jaise "1200.50") se minor units (120050) mein badalna
    static bool parseMinorUnits(const std::string& text, int64_t& outMinor);

    // Minor units (120050) ko wapas readable format ("1200.50") mein dikhana
    static std::string formatMinorUnits(int64_t minorUnits);

    // Safe addition aur multiplication with overflow check
    static bool safeAdd(int64_t a, int64_t b, int64_t& result);
    static bool safeMultiply(int64_t priceMinor, int64_t quantity, int64_t& result);
};

#endif
