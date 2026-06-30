#include "accounts/AccountJsonStore.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <string_view>
#include <system_error>
#include <unordered_set>

namespace postale::accounts {
namespace {

std::string escapeJson(const std::string_view value)
{
    std::ostringstream output;
    for (const char rawCharacter : value) {
        const auto character = static_cast<unsigned char>(rawCharacter);
        switch (character) {
        case '"':
            output << "\\\"";
            break;
        case '\\':
            output << "\\\\";
            break;
        case '\b':
            output << "\\b";
            break;
        case '\f':
            output << "\\f";
            break;
        case '\n':
            output << "\\n";
            break;
        case '\r':
            output << "\\r";
            break;
        case '\t':
            output << "\\t";
            break;
        default:
            if (character < 0x20U) {
                constexpr char digits[] = "0123456789abcdef";
                output << "\\u00"
                       << digits[(character >> 4U) & 0x0fU]
                       << digits[character & 0x0fU];
            } else {
                output << static_cast<char>(character);
            }
        }
    }
    return output.str();
}

void writeAccount(std::ostream& output, const Account& account)
{
    const auto text = [&](const std::string_view key, const std::string_view value) {
        output << "      \"" << key << "\": \"" << escapeJson(value) << '"';
    };

    output << "    {\n";
    text("account_id", account.accountId);
    output << ",\n";
    text("display_name", account.displayName);
    output << ",\n";
    text("email_address", account.emailAddress);
    output << ",\n";
    text("imap_host", account.imapHost);
    output << ",\n"
           << "      \"imap_port\": " << account.imapPort << ",\n";
    text("imap_security", toString(account.imapSecurity));
    output << ",\n";
    text("smtp_host", account.smtpHost);
    output << ",\n"
           << "      \"smtp_port\": " << account.smtpPort << ",\n";
    text("smtp_security", toString(account.smtpSecurity));
    output << ",\n";
    text("auth_method", toString(account.authMethod));
    output << ",\n";
    text("created_at", account.createdAt);
    output << ",\n";
    text("updated_at", account.updatedAt);
    output << ",\n"
           << "      \"enabled\": " << (account.enabled ? "true" : "false")
           << "\n"
           << "    }";
}

void appendUtf8(std::string& output, const unsigned int codePoint)
{
    if (codePoint <= 0x7fU) {
        output.push_back(static_cast<char>(codePoint));
    } else if (codePoint <= 0x7ffU) {
        output.push_back(static_cast<char>(0xc0U | (codePoint >> 6U)));
        output.push_back(static_cast<char>(0x80U | (codePoint & 0x3fU)));
    } else {
        if (codePoint > 0xffffU) {
            output.push_back(static_cast<char>(0xf0U | (codePoint >> 18U)));
            output.push_back(
                static_cast<char>(0x80U | ((codePoint >> 12U) & 0x3fU)));
            output.push_back(
                static_cast<char>(0x80U | ((codePoint >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (codePoint & 0x3fU)));
            return;
        }
        output.push_back(static_cast<char>(0xe0U | (codePoint >> 12U)));
        output.push_back(static_cast<char>(0x80U | ((codePoint >> 6U) & 0x3fU)));
        output.push_back(static_cast<char>(0x80U | (codePoint & 0x3fU)));
    }
}

class JsonReader {
public:
    explicit JsonReader(const std::string_view source)
        : source_{source}
    {
    }

    bool readDocument(std::vector<Account>& accounts)
    {
        if (!consume('{')) {
            return fail("atteso oggetto JSON");
        }

        bool foundSchema = false;
        bool foundAccounts = false;
        unsigned int schemaVersion = 0;

        skipWhitespace();
        while (!peek('}')) {
            const auto key = readString();
            if (!key || !consume(':')) {
                return fail("proprietà JSON non valida");
            }

            if (*key == "schema_version") {
                const auto value = readUnsigned();
                if (!value) {
                    return fail("schema_version non valida");
                }
                schemaVersion = *value;
                foundSchema = true;
            } else if (*key == "accounts") {
                if (!readAccounts(accounts)) {
                    return false;
                }
                foundAccounts = true;
            } else if (!skipValue()) {
                return false;
            }

            skipWhitespace();
            if (peek('}')) {
                break;
            }
            if (!consume(',')) {
                return fail("attesa virgola tra proprietà");
            }
        }

        if (!consume('}')) {
            return fail("oggetto JSON non terminato");
        }
        skipWhitespace();
        if (position_ != source_.size()) {
            return fail("dati inattesi dopo il documento");
        }
        if (!foundSchema || schemaVersion != 1U) {
            return fail("versione schema non supportata");
        }
        if (!foundAccounts) {
            return fail("elenco accounts mancante");
        }
        return true;
    }

    [[nodiscard]] const std::string& error() const noexcept
    {
        return error_;
    }

private:
    bool readAccounts(std::vector<Account>& accounts)
    {
        if (!consume('[')) {
            return fail("accounts deve essere un array");
        }
        skipWhitespace();
        while (!peek(']')) {
            Account account;
            if (!readAccount(account)) {
                return false;
            }
            if (!validate(account).empty()) {
                return fail("account non valido nel file");
            }
            if (std::ranges::find(
                    accounts,
                    account.accountId,
                    &Account::accountId)
                != accounts.end()) {
                return fail("account_id duplicato nel file");
            }
            accounts.push_back(std::move(account));

            skipWhitespace();
            if (peek(']')) {
                break;
            }
            if (!consume(',')) {
                return fail("attesa virgola tra account");
            }
        }
        return consume(']') || fail("array accounts non terminato");
    }

    bool readAccount(Account& account)
    {
        if (!consume('{')) {
            return fail("atteso oggetto account");
        }

        skipWhitespace();
        while (!peek('}')) {
            const auto key = readString();
            if (!key || !consume(':')) {
                return fail("proprietà account non valida");
            }

            if (!readAccountProperty(*key, account)) {
                return false;
            }

            skipWhitespace();
            if (peek('}')) {
                break;
            }
            if (!consume(',')) {
                return fail("attesa virgola nell'account");
            }
        }
        return consume('}') || fail("oggetto account non terminato");
    }

    bool readAccountProperty(const std::string& key, Account& account)
    {
        if (key == "account_id") {
            return readInto(account.accountId);
        }
        if (key == "display_name") {
            return readInto(account.displayName);
        }
        if (key == "email_address") {
            return readInto(account.emailAddress);
        }
        if (key == "imap_host") {
            return readInto(account.imapHost);
        }
        if (key == "imap_port") {
            return readPort(account.imapPort);
        }
        if (key == "imap_security") {
            return readSecurity(account.imapSecurity);
        }
        if (key == "smtp_host") {
            return readInto(account.smtpHost);
        }
        if (key == "smtp_port") {
            return readPort(account.smtpPort);
        }
        if (key == "smtp_security") {
            return readSecurity(account.smtpSecurity);
        }
        if (key == "auth_method") {
            const auto value = readString();
            if (!value) {
                return fail("auth_method non valido");
            }
            if (*value == "password") {
                account.authMethod = AuthMethod::Password;
                return true;
            }
            if (*value == "oauth2") {
                account.authMethod = AuthMethod::OAuth2;
                return true;
            }
            return fail("auth_method sconosciuto");
        }
        if (key == "created_at") {
            return readInto(account.createdAt);
        }
        if (key == "updated_at") {
            return readInto(account.updatedAt);
        }
        if (key == "enabled") {
            const auto value = readBoolean();
            if (!value) {
                return fail("enabled non valido");
            }
            account.enabled = *value;
            return true;
        }
        return skipValue();
    }

    bool readInto(std::string& destination)
    {
        const auto value = readString();
        if (!value) {
            return fail("atteso valore testuale");
        }
        destination = *value;
        return true;
    }

    bool readPort(std::uint16_t& destination)
    {
        const auto value = readUnsigned();
        if (!value || *value == 0U
            || *value > std::numeric_limits<std::uint16_t>::max()) {
            return fail("porta fuori intervallo");
        }
        destination = static_cast<std::uint16_t>(*value);
        return true;
    }

    bool readSecurity(TransportSecurity& destination)
    {
        const auto value = readString();
        if (!value) {
            return fail("sicurezza trasporto non valida");
        }
        if (*value == "none") {
            destination = TransportSecurity::None;
            return true;
        }
        if (*value == "starttls") {
            destination = TransportSecurity::StartTls;
            return true;
        }
        if (*value == "tls") {
            destination = TransportSecurity::Tls;
            return true;
        }
        return fail("sicurezza trasporto sconosciuta");
    }

    std::optional<std::string> readString()
    {
        skipWhitespace();
        if (position_ >= source_.size() || source_[position_] != '"') {
            return std::nullopt;
        }
        ++position_;

        std::string output;
        while (position_ < source_.size()) {
            const char character = source_[position_++];
            if (character == '"') {
                return output;
            }
            if (static_cast<unsigned char>(character) < 0x20U) {
                return std::nullopt;
            }
            if (character != '\\') {
                output.push_back(character);
                continue;
            }
            if (position_ >= source_.size()) {
                return std::nullopt;
            }

            const char escape = source_[position_++];
            switch (escape) {
            case '"':
            case '\\':
            case '/':
                output.push_back(escape);
                break;
            case 'b':
                output.push_back('\b');
                break;
            case 'f':
                output.push_back('\f');
                break;
            case 'n':
                output.push_back('\n');
                break;
            case 'r':
                output.push_back('\r');
                break;
            case 't':
                output.push_back('\t');
                break;
            case 'u': {
                const auto codePoint = readHexCodePoint();
                if (!codePoint) {
                    return std::nullopt;
                }
                appendUtf8(output, *codePoint);
                break;
            }
            default:
                return std::nullopt;
            }
        }
        return std::nullopt;
    }

    std::optional<unsigned int> readHexCodePoint()
    {
        const auto first = readHexUnit();
        if (!first) {
            return std::nullopt;
        }

        if (*first >= 0xd800U && *first <= 0xdbffU) {
            if (source_.substr(position_, 2) != "\\u") {
                return std::nullopt;
            }
            position_ += 2;
            const auto second = readHexUnit();
            if (!second || *second < 0xdc00U || *second > 0xdfffU) {
                return std::nullopt;
            }
            return 0x10000U
                + ((*first - 0xd800U) << 10U)
                + (*second - 0xdc00U);
        }
        if (*first >= 0xdc00U && *first <= 0xdfffU) {
            return std::nullopt;
        }
        return first;
    }

    std::optional<unsigned int> readHexUnit()
    {
        if (position_ + 4U > source_.size()) {
            return std::nullopt;
        }

        unsigned int value = 0;
        for (int index = 0; index < 4; ++index) {
            const char digit = source_[position_++];
            value <<= 4U;
            if (digit >= '0' && digit <= '9') {
                value += static_cast<unsigned int>(digit - '0');
            } else if (digit >= 'a' && digit <= 'f') {
                value += static_cast<unsigned int>(digit - 'a' + 10);
            } else if (digit >= 'A' && digit <= 'F') {
                value += static_cast<unsigned int>(digit - 'A' + 10);
            } else {
                return std::nullopt;
            }
        }
        return value;
    }

    std::optional<unsigned int> readUnsigned()
    {
        skipWhitespace();
        const char* begin = source_.data() + position_;
        const char* end = source_.data() + source_.size();
        unsigned int value = 0;
        const auto result = std::from_chars(begin, end, value);
        if (result.ec != std::errc{} || result.ptr == begin) {
            return std::nullopt;
        }
        position_ += static_cast<std::size_t>(result.ptr - begin);
        return value;
    }

    std::optional<bool> readBoolean()
    {
        skipWhitespace();
        if (source_.substr(position_, 4) == "true") {
            position_ += 4;
            return true;
        }
        if (source_.substr(position_, 5) == "false") {
            position_ += 5;
            return false;
        }
        return std::nullopt;
    }

    bool skipValue()
    {
        skipWhitespace();
        if (position_ >= source_.size()) {
            return fail("valore JSON mancante");
        }
        if (source_[position_] == '"') {
            return readString().has_value() || fail("stringa JSON non valida");
        }
        if (source_[position_] == '{') {
            ++position_;
            skipWhitespace();
            while (!peek('}')) {
                if (!readString() || !consume(':') || !skipValue()) {
                    return false;
                }
                if (peek('}')) {
                    break;
                }
                if (!consume(',')) {
                    return fail("oggetto JSON non valido");
                }
            }
            return consume('}') || fail("oggetto JSON non terminato");
        }
        if (source_[position_] == '[') {
            ++position_;
            skipWhitespace();
            while (!peek(']')) {
                if (!skipValue()) {
                    return false;
                }
                if (peek(']')) {
                    break;
                }
                if (!consume(',')) {
                    return fail("array JSON non valido");
                }
            }
            return consume(']') || fail("array JSON non terminato");
        }

        for (const auto literal : {"true", "false", "null"}) {
            const std::string_view value{literal};
            if (source_.substr(position_, value.size()) == value) {
                position_ += value.size();
                return true;
            }
        }

        return skipNumber();
    }

    bool skipNumber()
    {
        const auto start = position_;
        if (position_ < source_.size() && source_[position_] == '-') {
            ++position_;
        }
        if (position_ >= source_.size()) {
            position_ = start;
            return fail("valore JSON non valido");
        }

        if (source_[position_] == '0') {
            ++position_;
        } else if (source_[position_] >= '1' && source_[position_] <= '9') {
            while (position_ < source_.size()
                   && source_[position_] >= '0' && source_[position_] <= '9') {
                ++position_;
            }
        } else {
            position_ = start;
            return fail("valore JSON non valido");
        }

        if (position_ < source_.size() && source_[position_] == '.') {
            ++position_;
            const auto fractionStart = position_;
            while (position_ < source_.size()
                   && source_[position_] >= '0' && source_[position_] <= '9') {
                ++position_;
            }
            if (position_ == fractionStart) {
                position_ = start;
                return fail("numero JSON non valido");
            }
        }

        if (position_ < source_.size()
            && (source_[position_] == 'e' || source_[position_] == 'E')) {
            ++position_;
            if (position_ < source_.size()
                && (source_[position_] == '+' || source_[position_] == '-')) {
                ++position_;
            }
            const auto exponentStart = position_;
            while (position_ < source_.size()
                   && source_[position_] >= '0' && source_[position_] <= '9') {
                ++position_;
            }
            if (position_ == exponentStart) {
                position_ = start;
                return fail("esponente JSON non valido");
            }
        }
        return true;
    }

    bool consume(const char expected)
    {
        skipWhitespace();
        if (position_ >= source_.size() || source_[position_] != expected) {
            return false;
        }
        ++position_;
        return true;
    }

    bool peek(const char expected)
    {
        skipWhitespace();
        return position_ < source_.size() && source_[position_] == expected;
    }

    void skipWhitespace()
    {
        while (position_ < source_.size()
               && std::isspace(
                      static_cast<unsigned char>(source_[position_])) != 0) {
            ++position_;
        }
    }

    bool fail(const std::string_view message)
    {
        if (error_.empty()) {
            error_ = std::string{message} + " alla posizione "
                + std::to_string(position_);
        }
        return false;
    }

    std::string_view source_;
    std::size_t position_{0};
    std::string error_;
};

} // namespace

bool AccountJsonStore::save(
    const std::filesystem::path& filePath,
    const std::vector<Account>& accounts,
    std::string& error)
{
    std::unordered_set<std::string_view> accountIds;
    for (const auto& account : accounts) {
        if (!validate(account).empty()) {
            error = "impossibile salvare un account non valido";
            return false;
        }
        if (!accountIds.insert(account.accountId).second) {
            error = "impossibile salvare account_id duplicati";
            return false;
        }
    }

    std::error_code filesystemError;
    if (!filePath.parent_path().empty()) {
        std::filesystem::create_directories(
            filePath.parent_path(),
            filesystemError);
    }
    if (filesystemError) {
        error = "impossibile creare la directory di configurazione";
        return false;
    }

    auto temporaryPath = filePath;
    temporaryPath += ".tmp";
    std::ofstream output{temporaryPath, std::ios::binary | std::ios::trunc};
    if (!output) {
        error = "impossibile aprire il file temporaneo";
        return false;
    }

    output << "{\n  \"schema_version\": 1,\n  \"accounts\": [\n";
    for (std::size_t index = 0; index < accounts.size(); ++index) {
        writeAccount(output, accounts[index]);
        output << (index + 1U < accounts.size() ? ",\n" : "\n");
    }
    output << "  ]\n}\n";
    output.close();

    if (!output) {
        std::filesystem::remove(temporaryPath, filesystemError);
        error = "scrittura della configurazione non riuscita";
        return false;
    }

    std::filesystem::rename(temporaryPath, filePath, filesystemError);
    if (filesystemError) {
        std::filesystem::remove(temporaryPath, filesystemError);
        error = "sostituzione atomica della configurazione non riuscita";
        return false;
    }

    error.clear();
    return true;
}

LoadResult AccountJsonStore::load(const std::filesystem::path& filePath)
{
    if (!std::filesystem::exists(filePath)) {
        return {};
    }

    std::ifstream input{filePath, std::ios::binary};
    if (!input) {
        return {{}, "impossibile aprire il file account"};
    }

    const std::string contents{
        std::istreambuf_iterator<char>{input},
        std::istreambuf_iterator<char>{}};
    if (!input.good() && !input.eof()) {
        return {{}, "lettura del file account non riuscita"};
    }

    LoadResult result;
    JsonReader reader{contents};
    if (!reader.readDocument(result.accounts)) {
        result.accounts.clear();
        result.error = reader.error();
    }
    return result;
}

} // namespace postale::accounts
