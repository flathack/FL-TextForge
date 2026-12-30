#include "../src/text_file.h"

#include <cstdio>
#include <cstdlib>

#define CHECK(x) do { if (!(x)) { std::printf("%s:%d: %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

int main(int, char** argv)
{
    const std::u16string head = u"\uFEFF<?xml version=\"1.0\" encoding=\"UTF-16\"?>";
    const auto body = [&](const std::u16string& s) { return head + u"<RDL><PUSH/>" + s + u"<POP/></RDL>"; };

    // Encodings
    CHECK(DecodeText("\xC3\xA4") == u"ä");
    CHECK(DecodeText("\xEF\xBB\xBF\xC3\xA4") == u"ä");
    CHECK(DecodeText("\xE4\x80") == u"ä€");
    CHECK(DecodeText(std::string("\xFF\xFE\xE4\x00", 4)) == u"ä");
    CHECK(DecodeText("\xF0\x9F\x9A\x80") == u"🚀");
    CHECK(DecodeText("") == u"");

    // Structure
    Texts t;
    ParseTextFile("; note\r\n[names]\r\n 1 = A = B; C \r\n2=x\\ny\r\nbad\r\n0 = x\r\n4294967296 = x\r\n"
                  "[infocard 458755]\r\n\r\n[Secret]\r\n; hidden\r\n5 = 5\r\n\r\n"
                  "[Infocard  7]\r\n<RDL><TEXT>raw</TEXT></RDL>\r\n"
                  "[infocard 65536]\r\nlost\r\n[infocard]\r\nlost\r\n[NAMES]\r\n1 = again\r\n[oops]\r\nlost\r\n", "t", t);
    CHECK(t.names.size() == 2 && t.names[1] == u"again" && t.names[2] == u"x\ny");
    CHECK(t.infocards.size() == 2);
    CHECK(t.infocards[458755] == body(u"<TEXT>[Secret]</TEXT><PARA/><TEXT>5 = 5</TEXT><PARA/>"));
    CHECK(t.infocards[7] == head + u"<RDL><TEXT>raw</TEXT></RDL>");
    CHECK(t.problems.size() == 7);
    CHECK(t.problems[0].rfind("t:5: ", 0) == 0);

    Texts single;
    ParseTextFile("[names]\n3 = A = B; C", "t", single);
    CHECK(single.names[3] == u"A = B; C" && single.problems.empty());

    // A header must never become part of the infocard above it
    Texts headers;
    ParseTextFile("[names] ; my names\n7 = x\n[infocard 8] ; first\none\n[infocard9]\ntwo\n[infocards 10]\nlost\n[infocard 11]\n[Top Secret]; x\n", "t", headers);
    CHECK(headers.names[7] == u"x" && headers.infocards.size() == 3);
    CHECK(headers.infocards[8] == body(u"<TEXT>one</TEXT><PARA/>"));
    CHECK(headers.infocards[9] == body(u"<TEXT>two</TEXT><PARA/>"));
    CHECK(headers.infocards[11] == body(u"<TEXT>[Top Secret]; x</TEXT><PARA/>"));
    CHECK(headers.problems == std::vector<std::string>{"t:7: [infocard ID] needs a valid number, section ignored"});

    // Markup
    CHECK(BuildInfocard(u"a < b & <x>") == body(u"<TEXT>a &lt; b &amp; &lt;x&gt;</TEXT><PARA/>"));
    CHECK(BuildInfocard(u"<center><B>T</b></center>\n\nx") ==
          body(u"<JUST loc=\"center\"/><TRA data=\"1\" mask=\"1\" def=\"-2\"/><TEXT>T</TEXT><TRA data=\"0\" mask=\"1\" def=\"-1\"/><PARA/>"
               u"<JUST loc=\"left\"/><TEXT> </TEXT><PARA/><TEXT>x</TEXT><PARA/>"));
    // Red is the value the original infocards use, blue needs the sign bit.
    CHECK(BuildInfocard(u"<color=#ff0000>r").find(u"<TRA data=\"65280\" mask=\"-32\" def=\"31\"/>") != std::u16string::npos);
    CHECK(BuildInfocard(u"<color=#0000FF>b").find(u"data=\"-16777216\"") != std::u16string::npos);
    CHECK(BuildInfocard(u"<color=#0000GG>b").find(u"&lt;color=#0000GG&gt;b") != std::u16string::npos);

    // freelancer.ini
    const auto dlls = ParseResourceDlls("[Initial MP DLLs]\r\nDLL = Content.dll, X\r\n[resources]\r\nDLL = InfoCards.dll ; note\r\n"
                                        ";DLL = off.dll\r\ndll=..\\a b.dll\r\n[Data]\r\nDLL = no.dll\r\n");
    CHECK((dlls == std::vector<std::string>{"InfoCards.dll", "..\\a b.dll"}));

    // The shipped file changes nothing until examples are switched on, which are the ";" lines without a space.
    std::string example;
    std::FILE* f = std::fopen(argv[1], "rb");
    CHECK(f);
    for (int c; (c = std::fgetc(f)) != EOF;) example += static_cast<char>(c);
    std::fclose(f);
    Texts off;
    ParseTextFile(example, "example", off);
    CHECK(off.problems.empty() && off.names.empty() && off.infocards.empty());

    for (size_t i = 0; (i = example.find("\n;", i)) != example.npos; ++i)
        if (example[i + 2] != ' ' && example[i + 2] != '\r' && example[i + 2] != '\n') example.erase(i + 1, 1);
    Texts on;
    ParseTextFile(example, "example", on);
    CHECK(on.problems.empty() && on.names.size() == 3 && on.infocards.size() == 1);

    std::puts("text_file_test: OK");
}
