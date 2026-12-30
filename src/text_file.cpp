#include "text_file.h"

#include <optional>

namespace
{
constexpr char16_t kBom = 0xFEFF;
constexpr std::u16string_view kXmlHeader = u"<?xml version=\"1.0\" encoding=\"UTF-16\"?>";

template <typename Ch>
bool IsSpace(Ch c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

template <typename Ch>
std::basic_string_view<Ch> Trim(std::basic_string_view<Ch> s)
{
    while (!s.empty() && IsSpace(s.front())) s.remove_prefix(1);
    while (!s.empty() && IsSpace(s.back())) s.remove_suffix(1);
    return s;
}

// b must be lower case ASCII.
template <typename Ch>
bool EqualsNoCase(std::basic_string_view<Ch> a, std::string_view b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
    {
        Ch c = a[i];
        if (c >= 'A' && c <= 'Z') c = static_cast<Ch>(c + ('a' - 'A'));
        if (c != static_cast<Ch>(b[i])) return false;
    }
    return true;
}

template <typename Ch>
bool StartsWithNoCase(std::basic_string_view<Ch> s, std::string_view prefix)
{
    return s.size() >= prefix.size() && EqualsNoCase(s.substr(0, prefix.size()), prefix);
}

// Removes and returns the first line, without its line break.
template <typename Ch>
std::basic_string_view<Ch> TakeLine(std::basic_string_view<Ch>& rest)
{
    const size_t end = rest.find(static_cast<Ch>('\n'));
    auto line = rest.substr(0, end);
    rest.remove_prefix(end == rest.npos ? rest.size() : end + 1);
    if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
    return line;
}

std::optional<uint32_t> ParseId(std::u16string_view s)
{
    if (s.empty()) return std::nullopt;
    uint64_t value = 0;
    for (char16_t c : s)
    {
        if (c < u'0' || c > u'9') return std::nullopt;
        value = value * 10 + (c - u'0');
        if (value > 0xFFFFFFFFu) return std::nullopt;
    }
    if (value == 0) return std::nullopt;
    return static_cast<uint32_t>(value);
}

void AppendCodePoint(std::u16string& out, uint32_t cp)
{
    if (cp >= 0x10000)
    {
        cp -= 0x10000;
        out += static_cast<char16_t>(0xD800 + (cp >> 10));
        out += static_cast<char16_t>(0xDC00 + (cp & 0x3FF));
    }
    else
    {
        out += static_cast<char16_t>(cp);
    }
}

std::optional<std::u16string> DecodeUtf8(std::string_view s)
{
    std::u16string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size();)
    {
        const auto lead = static_cast<unsigned char>(s[i++]);
        if (lead < 0x80)
        {
            out += static_cast<char16_t>(lead);
            continue;
        }
        const int extra = lead >= 0xF0 && lead <= 0xF4 ? 3 : lead >= 0xE0 && lead < 0xF0 ? 2 : lead >= 0xC2 && lead < 0xE0 ? 1 : 0;
        if (extra == 0 || i + extra > s.size()) return std::nullopt;
        uint32_t cp = lead & (0x3F >> extra);
        for (int k = 0; k < extra; ++k)
        {
            const auto next = static_cast<unsigned char>(s[i++]);
            if ((next & 0xC0) != 0x80) return std::nullopt;
            cp = (cp << 6) | (next & 0x3F);
        }
        const uint32_t smallest = extra == 1 ? 0x80 : extra == 2 ? 0x800 : 0x10000;
        if (cp < smallest || cp > 0x10FFFF || (cp >= 0xD800 && cp < 0xE000)) return std::nullopt;
        AppendCodePoint(out, cp);
    }
    return out;
}

std::u16string DecodeWindows1252(std::string_view s)
{
    static constexpr char16_t kHigh[32] = {
        0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
        0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};
    std::u16string out;
    out.reserve(s.size());
    for (char ch : s)
    {
        const auto c = static_cast<unsigned char>(ch);
        out += c >= 0x80 && c < 0xA0 ? kHigh[c - 0x80] : static_cast<char16_t>(c);
    }
    return out;
}

void AppendAscii(std::u16string& out, std::string_view s)
{
    out.append(s.begin(), s.end());
}

// ---------------------------------------------------------------------------
// Infocard markup. The TRA/JUST values are the ones the original infocards use.
// ---------------------------------------------------------------------------
class InfocardWriter
{
public:
    void Line(std::u16string_view line)
    {
        line = Trim(line);
        bool hasText = false;
        std::u16string text;
        const auto flush = [&] {
            if (text.empty()) return;
            Text(text);
            text.clear();
            hasText = true;
        };

        for (size_t i = 0; i < line.size();)
        {
            if (line[i] == u'<')
            {
                const size_t end = line.find(u'>', i);
                std::string tagXml;
                if (end != line.npos && Tag(line.substr(i + 1, end - i - 1), tagXml))
                {
                    flush();
                    AppendAscii(xml_, tagXml);
                    i = end + 1;
                    continue;
                }
            }
            text += line[i++];
        }
        flush();
        if (!hasText) Text(u" "); // like the original infocards: an empty paragraph would collapse
        AppendAscii(xml_, "<PARA/>");
        if (alignLeftNext_) AppendAscii(xml_, "<JUST loc=\"left\"/>");
        alignLeftNext_ = false;
    }

    const std::u16string& Xml() const { return xml_; }

private:
    void Text(std::u16string_view text)
    {
        AppendAscii(xml_, "<TEXT>");
        for (char16_t c : text)
        {
            if (c == u'&') AppendAscii(xml_, "&amp;");
            else if (c == u'<') AppendAscii(xml_, "&lt;");
            else if (c == u'>') AppendAscii(xml_, "&gt;");
            else if (c >= 0x20 || c == u'\t') xml_ += c; // other control characters are invalid XML
        }
        AppendAscii(xml_, "</TEXT>");
    }

    // Returns false for anything that is not one of our tags; it is then shown as plain text.
    bool Tag(std::u16string_view tag, std::string& xml)
    {
        struct Simple { const char* name; const char* xml; };
        static constexpr Simple kSimple[] = {
            {"b", "<TRA data=\"1\" mask=\"1\" def=\"-2\"/>"},
            {"/b", "<TRA data=\"0\" mask=\"1\" def=\"-1\"/>"},
            {"i", "<TRA data=\"2\" mask=\"2\" def=\"-3\"/>"},
            {"/i", "<TRA data=\"0\" mask=\"2\" def=\"-1\"/>"},
            {"u", "<TRA data=\"4\" mask=\"4\" def=\"-5\"/>"},
            {"/u", "<TRA data=\"0\" mask=\"4\" def=\"-1\"/>"},
            {"/color", "<TRA data=\"96\" mask=\"-32\" def=\"-1\"/>"},
        };
        for (const Simple& s : kSimple)
        {
            if (!EqualsNoCase(tag, s.name)) continue;
            xml = s.xml;
            return true;
        }
        if (EqualsNoCase(tag, "center") || EqualsNoCase(tag, "right"))
        {
            alignLeftNext_ = false;
            xml = EqualsNoCase(tag, "center") ? "<JUST loc=\"center\"/>" : "<JUST loc=\"right\"/>";
            return true;
        }
        if (EqualsNoCase(tag, "/center") || EqualsNoCase(tag, "/right"))
        {
            alignLeftNext_ = true; // alignment belongs to the paragraph, so it ends with the line
            return true;
        }
        if (StartsWithNoCase(tag, "color=#") && tag.size() == 13)
        {
            uint32_t rgb = 0;
            for (char16_t c : tag.substr(7))
            {
                const int digit = c >= u'0' && c <= u'9' ? c - u'0'
                                : c >= u'a' && c <= u'f' ? c - u'a' + 10
                                : c >= u'A' && c <= u'F' ? c - u'A' + 10 : -1;
                if (digit < 0) return false;
                rgb = rgb * 16 + static_cast<uint32_t>(digit);
            }
            // 0xBBGGRR00, written as a signed number because the game reads it with wcstol.
            const uint32_t data = (rgb & 0xFF) << 24 | (rgb & 0xFF00) << 8 | (rgb >> 16) << 8;
            xml = "<TRA data=\"" + std::to_string(static_cast<int32_t>(data)) + "\" mask=\"-32\" def=\"31\"/>";
            return true;
        }
        return false;
    }

    std::u16string xml_;
    bool alignLeftNext_ = false;
};

// ---------------------------------------------------------------------------
// File structure
// ---------------------------------------------------------------------------
class Parser
{
public:
    Parser(const std::string& fileName, Texts& out) : fileName_(fileName), out_(out) {}

    void Run(std::u16string_view text)
    {
        while (!text.empty())
        {
            ++lineNo_;
            Line(TakeLine(text));
        }
        FinishInfocard();
    }

private:
    enum class Section { None, Names, Infocard, Skipped };

    void Line(std::u16string_view line)
    {
        const auto trimmed = Trim(line);
        if (!trimmed.empty() && trimmed.front() == u';') return;
        if (Header(trimmed)) return;

        switch (section_)
        {
        case Section::Infocard:
            body_.append(line);
            body_ += u'\n';
            break;
        case Section::Names:
            if (!trimmed.empty()) Name(trimmed);
            break;
        case Section::None:
            if (!trimmed.empty()) Problem("text outside of [names] / [infocard ID] ignored");
            break;
        case Section::Skipped:
            break;
        }
    }

    bool Header(std::u16string_view line)
    {
        if (!line.empty() && line.front() == u'[') line = Trim(line.substr(0, line.find(u';'))); // [names] ; comment
        if (line.size() < 2 || line.front() != u'[' || line.back() != u']') return false;
        const auto inner = Trim(line.substr(1, line.size() - 2));

        if (EqualsNoCase(inner, "names"))
        {
            FinishInfocard();
            section_ = Section::Names;
            return true;
        }
        if (StartsWithNoCase(inner, "infocard"))
        {
            FinishInfocard();
            const auto id = ParseId(Trim(inner.substr(8)));
            if (!id || (*id & 0xFFFF) == 0)
            {
                Problem("[infocard ID] needs a valid number, section ignored");
                section_ = Section::Skipped;
                return true;
            }
            section_ = Section::Infocard;
            id_ = *id;
            idLine_ = lineNo_;
            return true;
        }
        if (section_ == Section::Infocard) return false; // "[Classified]" is ordinary infocard text
        Problem("unknown section, expected [names] or [infocard ID]");
        section_ = Section::Skipped;
        return true;
    }

    void Name(std::u16string_view line)
    {
        const size_t eq = line.find(u'=');
        const auto id = eq == line.npos ? std::nullopt : ParseId(Trim(line.substr(0, eq)));
        if (!id)
        {
            Problem("expected \"ID = text\"");
            return;
        }
        std::u16string text(Trim(line.substr(eq + 1)));
        for (size_t pos = 0; (pos = text.find(u"\\n", pos)) != text.npos; ++pos) text.replace(pos, 2, u"\n");
        if (text.size() > 0xFFFF)
        {
            Problem("name is too long");
            return;
        }
        Store(out_.names, *id, std::move(text), lineNo_);
    }

    void FinishInfocard()
    {
        if (section_ == Section::Infocard) Store(out_.infocards, id_, BuildInfocard(body_), idLine_);
        body_.clear();
    }

    void Store(std::map<uint32_t, std::u16string>& map, uint32_t id, std::u16string text, int line)
    {
        if (!map.insert_or_assign(id, std::move(text)).second)
            Problem("ID " + std::to_string(id) + " is defined twice, the last one wins", line);
    }

    void Problem(const std::string& message, int line = 0)
    {
        out_.problems.push_back(fileName_ + ":" + std::to_string(line ? line : lineNo_) + ": " + message);
    }

    const std::string& fileName_;
    Texts& out_;
    Section section_ = Section::None;
    int lineNo_ = 0;
    uint32_t id_ = 0;
    int idLine_ = 0;
    std::u16string body_;
};
} // namespace

std::u16string DecodeText(std::string_view bytes)
{
    if (bytes.substr(0, 2) == "\xFF\xFE")
    {
        std::u16string out;
        for (size_t i = 2; i + 1 < bytes.size(); i += 2)
            out += static_cast<char16_t>(static_cast<unsigned char>(bytes[i]) | static_cast<unsigned char>(bytes[i + 1]) << 8);
        return out;
    }
    if (bytes.substr(0, 3) == "\xEF\xBB\xBF") bytes.remove_prefix(3);
    if (auto utf8 = DecodeUtf8(bytes)) return *utf8;
    return DecodeWindows1252(bytes);
}

std::u16string BuildInfocard(std::u16string_view body)
{
    std::u16string out(1, kBom); // the game skips the first character of this resource unseen
    body = Trim(body);

    if (StartsWithNoCase(body, "<?xml")) return out.append(body);
    out.append(kXmlHeader);
    if (StartsWithNoCase(body, "<rdl>")) return out.append(body);

    InfocardWriter writer;
    while (!body.empty()) writer.Line(TakeLine(body));
    return out.append(u"<RDL><PUSH/>").append(writer.Xml()).append(u"<POP/></RDL>");
}

void ParseTextFile(std::string_view bytes, const std::string& fileName, Texts& out)
{
    Parser(fileName, out).Run(DecodeText(bytes));
}

std::vector<std::string> ParseResourceDlls(std::string_view ini)
{
    std::vector<std::string> dlls;
    bool inResources = false;
    while (!ini.empty())
    {
        auto line = TakeLine(ini);
        line = Trim(line.substr(0, line.find(';')));
        if (line.empty()) continue;
        if (line.front() == '[')
        {
            inResources = StartsWithNoCase(line, "[resources]");
            continue;
        }
        const size_t eq = line.find('=');
        if (!inResources || eq == line.npos || !EqualsNoCase(Trim(line.substr(0, eq)), "dll")) continue;
        const auto value = line.substr(eq + 1);
        dlls.emplace_back(Trim(value.substr(0, value.find(','))));
    }
    return dlls;
}
