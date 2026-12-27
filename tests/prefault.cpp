// The macOS bootstrap check runs this against the system standard
// library with AddressSanitizer container checks enabled.
#include "targets.h"
#include "support/support.cpp"

int main() {
    Ftl::set_jobs(2);
    // Like the lexer, append a large input after an existing prefix.
    // The reserved tail stays outside the vector's live range until resize.
    constexpr usize prefix = 160, bytes = 5 * 1024 * 1024;
    Vec<u8> tokens(prefix, 17);
    tokens.reserve(prefix + bytes);
    Ftl::prefault(tokens.data() + prefix, bytes);
    if (tokens.size() != prefix || tokens.back() != 17) return 1;
    tokens.resize(prefix + bytes, 96);
    return tokens.back() != 96;
}
