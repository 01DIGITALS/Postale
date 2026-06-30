#include "packs/PackCrypto.h"

#include <openssl/evp.h>

#include <array>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>

namespace postale::packs {
namespace {

using DigestContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;

std::optional<std::string> finishDigest(EVP_MD_CTX* context)
{
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned int digestLength = 0;
    if (EVP_DigestFinal_ex(context, digest.data(), &digestLength) != 1) {
        return std::nullopt;
    }

    std::ostringstream encoded;
    encoded << std::hex << std::setfill('0');
    for (unsigned int index = 0; index < digestLength; ++index) {
        encoded << std::setw(2)
                << static_cast<unsigned int>(digest[index]);
    }
    return encoded.str();
}

DigestContext createContext()
{
    DigestContext context{EVP_MD_CTX_new(), &EVP_MD_CTX_free};
    if (!context
        || EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1) {
        return {nullptr, &EVP_MD_CTX_free};
    }
    return context;
}

} // namespace

std::optional<std::string> PackCrypto::sha256(const std::string_view data)
{
    auto context = createContext();
    if (!context
        || EVP_DigestUpdate(context.get(), data.data(), data.size()) != 1) {
        return std::nullopt;
    }
    return finishDigest(context.get());
}

std::optional<std::string> PackCrypto::sha256File(
    const std::filesystem::path& filePath)
{
    std::ifstream input{filePath, std::ios::binary};
    if (!input) {
        return std::nullopt;
    }

    auto context = createContext();
    if (!context) {
        return std::nullopt;
    }

    std::array<char, 64 * 1024> buffer{};
    while (input) {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const auto count = input.gcount();
        if (count > 0
            && EVP_DigestUpdate(
                   context.get(),
                   buffer.data(),
                   static_cast<std::size_t>(count))
                != 1) {
            return std::nullopt;
        }
    }
    if (!input.eof()) {
        return std::nullopt;
    }
    return finishDigest(context.get());
}

bool PackCrypto::isSha256(const std::string_view value) noexcept
{
    if (value.size() != 64) {
        return false;
    }
    for (const char character : value) {
        const bool digit = character >= '0' && character <= '9';
        const bool lowercaseHex = character >= 'a' && character <= 'f';
        if (!digit && !lowercaseHex) {
            return false;
        }
    }
    return true;
}

} // namespace postale::packs
