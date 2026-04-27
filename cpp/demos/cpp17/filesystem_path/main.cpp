#include <filesystem>
#include <functional>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace {

template <typename CharT>
std::string HexUnits(std::basic_string_view<CharT> text) {
    std::ostringstream output;
    output << '[';

    for (std::size_t index = 0; index < text.size(); ++index) {
        if (index != 0) {
            output << ' ';
        }

        using UnsignedT = std::conditional_t<(sizeof(CharT) <= sizeof(unsigned int)), unsigned int, unsigned long long>;
        const auto value = static_cast<UnsignedT>(static_cast<typename std::make_unsigned<CharT>::type>(text[index]));
        output << "0x" << std::uppercase << std::hex << std::setw(static_cast<int>(sizeof(CharT) * 2))
               << std::setfill('0') << value;
    }

    output << ']';
    return output.str();
}

std::string EscapeNarrow(std::string_view text) {
    std::ostringstream output;
    output << '"';

    for (unsigned char ch : text) {
        switch (ch) {
        case '\\':
            output << "\\\\";
            break;
        case '"':
            output << "\\\"";
            break;
        case '\0':
            output << "\\0";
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
            if (ch >= 0x20 && ch <= 0x7E) {
                output << static_cast<char>(ch);
            } else {
                output << "\\x" << std::uppercase << std::hex << std::setw(2) << std::setfill('0')
                       << static_cast<unsigned int>(ch) << std::dec;
            }
            break;
        }
    }

    output << '"';
    return output.str();
}

std::string EscapeWide(std::wstring_view text) {
    std::ostringstream output;
    output << '"';

    for (wchar_t ch : text) {
        switch (ch) {
        case L'\\':
            output << "\\\\";
            break;
        case L'"':
            output << "\\\"";
            break;
        case L'\0':
            output << "\\0";
            break;
        case L'\n':
            output << "\\n";
            break;
        case L'\r':
            output << "\\r";
            break;
        case L'\t':
            output << "\\t";
            break;
        default:
            if (ch >= 0x20 && ch <= 0x7E) {
                output << static_cast<char>(ch);
            } else {
                output << "\\u" << std::uppercase << std::hex << std::setw(4) << std::setfill('0')
                       << static_cast<unsigned int>(ch) << std::dec;
            }
            break;
        }
    }

    output << '"';
    return output.str();
}

template <typename CharT>
std::string DescribeInput(const std::basic_string<CharT>& value);

template <>
std::string DescribeInput(const std::string& value) {
    return EscapeNarrow(value) + " bytes=" + HexUnits<char>(value);
}

template <>
std::string DescribeInput(const std::wstring& value) {
    return EscapeWide(value) + " code_units=" + HexUnits<wchar_t>(value);
}

std::string DescribePathString(const std::string& value) {
    return EscapeNarrow(value) + " bytes=" + HexUnits<char>(value);
}

std::string DescribePathString(const std::wstring& value) {
    return EscapeWide(value) + " code_units=" + HexUnits<wchar_t>(value);
}

std::string DescribeUtf8(const std::filesystem::path& value) {
    const auto utf8 = value.generic_u8string();
    return EscapeNarrow(utf8) + " bytes=" + HexUnits<char>(utf8);
}

struct PathCase {
    std::string name;
    std::string input_type;
    std::string input_value;
    std::function<std::filesystem::path()> create;
};

void PrintPathReport(const std::filesystem::path& path) {
    std::cout << "  construct_result : success\n";
    std::cout << "  native()         : " << DescribePathString(path.native()) << '\n';
    std::cout << "  generic_u8string : " << DescribeUtf8(path) << '\n';
    std::cout << "  empty()          : " << std::boolalpha << path.empty() << '\n';
    std::cout << "  is_absolute()    : " << std::boolalpha << path.is_absolute() << '\n';
    std::cout << "  is_relative()    : " << std::boolalpha << path.is_relative() << '\n';
    std::cout << "  has_root_name()  : " << std::boolalpha << path.has_root_name() << '\n';
    std::cout << "  has_root_dir()   : " << std::boolalpha << path.has_root_directory() << '\n';
    std::cout << "  lexically_normal : " << DescribeUtf8(path.lexically_normal()) << '\n';
}

void RunCase(const PathCase& path_case) {
    std::cout << "=== " << path_case.name << " ===\n";
    std::cout << "  input_type       : " << path_case.input_type << '\n';
    std::cout << "  input_value      : " << path_case.input_value << '\n';

    try {
        const auto path = path_case.create();
        PrintPathReport(path);
    } catch (const std::filesystem::filesystem_error& ex) {
        std::cout << "  construct_result : exception\n";
        std::cout << "  exception_type   : std::filesystem::filesystem_error\n";
        std::cout << "  message          : " << ex.what() << '\n';
    } catch (const std::exception& ex) {
        std::cout << "  construct_result : exception\n";
        std::cout << "  exception_type   : std::exception\n";
        std::cout << "  message          : " << ex.what() << '\n';
    }

    std::cout << '\n';
}

}  // namespace

int main() {
    const std::string empty_string;
    const std::string ascii_relative = R"(folder\file.txt)";
    const std::string ascii_absolute = R"(C:\Temp\demo.txt)";
    const std::string chinese_utf8 = u8"测试目录\\文件.txt";
    const std::wstring chinese_wide = L"测试目录\\文件.txt";
    const std::string reserved_chars = R"(bad<name>|"?.txt)";
    const std::string trailing_space = "folder\\name ";
    const std::string trailing_dot = "folder\\name.";
    const std::string malformed_utf8 = std::string("bad") + '\xFF' + '\xFE' + "utf8";
    const std::string embedded_nul("ab\0cd", 5);
    const std::wstring reserved_wide = L"bad<wide>.txt";

    const std::vector<PathCase> cases = {
        {"const char* empty literal", "const char*", DescribeInput(std::string("")), [] { return std::filesystem::path(""); }},
        {"std::string empty", "std::string", DescribeInput(empty_string), [empty_string] { return std::filesystem::path(empty_string); }},
        {"const char* dot", "const char*", DescribeInput(std::string(".")), [] { return std::filesystem::path("."); }},
        {"std::string ASCII relative", "std::string", DescribeInput(ascii_relative), [ascii_relative] { return std::filesystem::path(ascii_relative); }},
        {"std::string Windows absolute", "std::string", DescribeInput(ascii_absolute), [ascii_absolute] { return std::filesystem::path(ascii_absolute); }},
        {"const char* UTF-8 Chinese", "const char*", DescribeInput(chinese_utf8), [chinese_utf8] { return std::filesystem::path(chinese_utf8); }},
        {"const wchar_t* Chinese", "const wchar_t*", DescribeInput(chinese_wide), [chinese_wide] { return std::filesystem::path(chinese_wide.c_str()); }},
        {"std::wstring Chinese", "std::wstring", DescribeInput(chinese_wide), [chinese_wide] { return std::filesystem::path(chinese_wide); }},
        {"std::filesystem::u8path Chinese", "UTF-8 helper", DescribeInput(chinese_utf8), [chinese_utf8] { return std::filesystem::u8path(chinese_utf8); }},
        {"std::string reserved characters", "std::string", DescribeInput(reserved_chars), [reserved_chars] { return std::filesystem::path(reserved_chars); }},
        {"std::wstring reserved characters", "std::wstring", DescribeInput(reserved_wide), [reserved_wide] { return std::filesystem::path(reserved_wide); }},
        {"std::string trailing space", "std::string", DescribeInput(trailing_space), [trailing_space] { return std::filesystem::path(trailing_space); }},
        {"std::string trailing dot", "std::string", DescribeInput(trailing_dot), [trailing_dot] { return std::filesystem::path(trailing_dot); }},
        {"std::string malformed UTF-8-like bytes", "std::string", DescribeInput(malformed_utf8), [malformed_utf8] { return std::filesystem::path(malformed_utf8); }},
        {"std::string embedded NUL", "std::string", DescribeInput(embedded_nul), [embedded_nul] { return std::filesystem::path(embedded_nul); }}
    };

    std::cout << "C++17 std::filesystem::path constructor playground\n";
    std::cout << "Note: construction success does not guarantee the path is usable by the operating system.\n";
    std::cout << "      Windows narrow-string behavior can vary with compiler, CRT, locale, and source encoding.\n\n";

    for (const auto& path_case : cases) {
        RunCase(path_case);
    }

    return 0;
}
