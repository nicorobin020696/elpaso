#pragma once

#include <string>

namespace crypto {

std::string sha256(const std::string& data);  // raw 32 bytes
std::string hmacSha256(const std::string& key, const std::string& data);
std::string toHex(const std::string& raw);
std::string fromHex(const std::string& hex);

// Passwords are stored as  pbkdf2_sha256$<iterations>$<salt hex>$<hash hex>
std::string hashPassword(const std::string& password);
bool verifyPassword(const std::string& password, const std::string& stored);

// PBKDF2 with an explicit salt and iteration count (exposed for testing)
std::string pbkdf2Sha256(const std::string& password, const std::string& salt, unsigned iterations, size_t keyLen);

bool constantTimeEquals(const std::string& a, const std::string& b);

}  // namespace crypto
