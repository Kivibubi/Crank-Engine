// ============================================================
//  CRANK ENGINE - Kod editoru widget (hata vurgulamali)
// ============================================================
#include "crank_ui.h"

namespace ck {

void CodeEditor::setText(const std::string& s) {
    lines = split(s, '\n');
    if (lines.empty()) lines.push_back("");
    curLine = 0; curCol = 0; scrollY = 0; dirty = false; }
std::string CodeEditor::getText() const { return join(lines, "\n"); }

void CodeEditor::setErrors(const std::vector<Diag>& diags) {
    errors.clear();
    for (auto& d : diags) {
        if (d.file != fileLabel) continue;
        CodeDiag e;
        e.line = d.line - 1;
        e.msg = fmt("%d: %s", d.line, d.msg.c_str());
        e.isErr = d.isErr;
        errors.push_back(e); } }

void CodeEditor::insertText(const std::string& t) {
    if (curLine < 0 || curLine >= (int)lines.size()) return;
    std::string& l = lines[curLine];
    // otomatik girinti: yeni satirda onceki girintiyi koru
    l.insert(curCol, t);
    curCol += (int)t.size();
    dirty = true; }
void CodeEditor::backspace() {
    if (curLine < 0 || curLine >= (int)lines.size()) return;
    std::string& l = lines[curLine];
    if (curCol > 0) { l.erase(curCol - 1, 1); curCol--; }
    else if (curLine > 0) {   // onceki satirla birles
        int prevLen = (int)lines[curLine - 1].size();
        lines[curLine - 1] += l;
        lines.erase(lines.begin() + curLine);
        curLine--; curCol = prevLen; }
    dirty = true; }
void CodeEditor::newline() {
    if (curLine < 0 || curLine >= (int)lines.size()) return;
    std::string& l = lines[curLine];
    // girinti kopyala
    std::string indent;
    for (char c : l) { if (c == ' ' || c == '\t') indent += c; else break; }
    if (curCol > 0 && curCol <= (int)l.size() && l[curCol - 1] == '{') indent += "    ";
    std::string rest = l.substr(curCol);
    l = l.substr(0, curCol);
    lines.insert(lines.begin() + curLine + 1, indent + rest);
    curLine++; curCol = (int)indent.size();
    dirty = true; }

// sozdizimi renkleri (cpp/python) - basit token tarama
static bool isIdentChar(char c) { return isalnum((unsigned char)c) || c == '_'; }

static const char* g_cppKeys[] = { "int","float","double","void","bool","char","const","static","extern","return","if","else","while","for","struct","class","public","private","namespace","using","include","nullptr","true","false","new","delete","switch","case","break","continue","auto","unsigned","sizeof","template","typename","try","catch","throw", nullptr };
static const char* g_pyKeys[] = { "def","import","from","return","if","elif","else","while","for","in","not","and","or","class","try","except","with","as","pass","break","continue","lambda","True","False","None","global","print","int","str","float","bool","self", nullptr };

int CodeEditor::drawLineColored(Renderer& r, float x, float y, const std::string& s, const Color& base) {
    // cumle bilesik renklendirme; genislik doner
    const char** keys = (lang == "python") ? g_pyKeys : g_cppKeys;
    float cx = x;
    size_t i = 0;
    while (i < s.size()) {
        char c = s[i];
        if (isspace((unsigned char)c)) { cx += 7.5f; i++; continue; }
        if (c == '#') { // python yorum
            r.drawText2D(CK_FONT_MONO, cx, y, s.substr(i), Color::fromHex(0x6C8060));
            cx += r.textSize(CK_FONT_MONO, s.substr(i)).x; break; }
        if (c == '/' && i + 1 < s.size() && s[i+1] == '/') {  // cpp yorum
            r.drawText2D(CK_FONT_MONO, cx, y, s.substr(i), Color::fromHex(0x6C8060));
            cx += r.textSize(CK_FONT_MONO, s.substr(i)).x; break; }
        if (c == '"' || c == '\'') {  // dizi
            size_t j = i + 1;
            while (j < s.size() && s[j] != c) { if (s[j] == '\\') j++; j++; }
            std::string lit = s.substr(i, std::min(j + 1, s.size()) - i);
            r.drawText2D(CK_FONT_MONO, cx, y, lit, Color::fromHex(0xC8A050));
            cx += r.textSize(CK_FONT_MONO, lit).x;
            i = j + 1; continue; }
        if (isdigit((unsigned char)c)) {
            size_t j = i;
            while (j < s.size() && (isdigit((unsigned char)s[j]) || s[j] == '.')) j++;
            std::string num = s.substr(i, j - i);
            r.drawText2D(CK_FONT_MONO, cx, y, num, Color::fromHex(0xD08050));
            cx += r.textSize(CK_FONT_MONO, num).x;
            i = j; continue; }
        if (isIdentChar(c)) {
            size_t j = i;
            while (j < s.size() && isIdentChar(s[j])) j++;
            std::string word = s.substr(i, j - i);
            Color col = base;
            for (int k = 0; keys[k]; ++k) if (word == keys[k]) { col = Color::fromHex(0x70B0E0); break; }
            if (col == base) {
                if (word == "crankpy" || word == "crank" || word == "CkApiTable" || word == "api") col = Color::fromHex(0xB0A0E0); }
            r.drawText2D(CK_FONT_MONO, cx, y, word, col);
            cx += r.textSize(CK_FONT_MONO, word).x;
            i = j; continue; }
        r.drawText2D(CK_FONT_MONO, cx, y, s.substr(i, 1), Color::fromHex(0xA8B090));
        cx += r.textSize(CK_FONT_MONO, s.substr(i, 1)).x;
        i++; }
    return (int)(cx - x); }

bool CodeEditor::draw(Renderer& r, Gui& gui, const Rect& area, WinInput& in, double dt) {
    if (focused) {
        // klavye girdisi
        if (!in.textLen && gui.typedText().empty()) blink += dt;
        else blink += dt;
        std::string typed = gui.typedText();
        for (char c : typed) {
            if (c == '\r') continue;
            if (c == '\t') insertText("    ");
            else insertText(std::string(1, c)); }
        if (gui.keyPressed(WK_RETURN)) newline();
        if (gui.keyPressed(WK_BACKSPACE)) backspace();
        if (gui.keyPressed(WK_DELETE) && curLine < (int)lines.size()) {
            std::string& l = lines[curLine];
            if (curCol < (int)l.size()) l.erase(curCol, 1);
            else if (curLine + 1 < (int)lines.size()) { l += lines[curLine + 1]; lines.erase(lines.begin() + curLine + 1); }
            dirty = true; }
        if (gui.keyPressed(WK_LEFT)) { if (curCol > 0) curCol--; else if (curLine > 0) { curLine--; curCol = (int)lines[curLine].size(); } }
        if (gui.keyPressed(WK_RIGHT)) { if (curLine < (int)lines.size() && curCol < (int)lines[curLine].size()) curCol++; else if (curLine + 1 < (int)lines.size()) { curLine++; curCol = 0; } }
        if (gui.keyPressed(WK_UP) && curLine > 0) curLine--;
        if (gui.keyPressed(WK_DOWN) && curLine + 1 < (int)lines.size()) curLine++;
        if (gui.keyPressed(WK_HOME)) curCol = 0;
        if (gui.keyPressed(WK_END) && curLine < (int)lines.size()) curCol = (int)lines[curLine].size();
        if (curLine < (int)lines.size() && curCol > (int)lines[curLine].size()) curCol = (int)lines[curLine].size();
        // kaydirma takibi
        int lineH = 15;
        int vis = area.h / lineH;
        if (curLine < scrollY) scrollY = curLine;
        if (curLine >= scrollY + vis - 1) scrollY = curLine - vis + 2;
        if (gui.mouseIn(area) && in.wheelDelta != 0) {
            scrollY -= in.wheelDelta * 3;
            if (scrollY < 0) scrollY = 0;
            if (scrollY > (int)lines.size() - vis + 1) scrollY = std::max(0, (int)lines.size() - vis + 1); } }
    // arkaplan
    r.drawRect2D((float)area.x, (float)area.y, (float)area.w, (float)area.h, skin::ConsoleBg);
    r.drawRectOutline2D((float)area.x, (float)area.y, (float)area.w, (float)area.h, focused ? skin::Accent : skin::BevelDark, 1);
    // satir numarasi alani
    int lineH = 15;
    int numW = 44;
    Rect numArea(area.x + 1, area.y + 1, numW, area.h - 2);
    Rect textArea(area.x + 1 + numW, area.y + 1, area.w - numW - 2, area.h - 2);
    r.drawRect2D((float)numArea.x, (float)numArea.y, (float)numArea.w, (float)numArea.h, Color::fromHex(0x252B1E));
    r.clipBegin(textArea);
    int vis = textArea.h / lineH;
    for (int i = scrollY; i < (int)lines.size() && i < scrollY + vis; ++i) {
        int y = textArea.y + (i - scrollY) * lineH;
        // hata satiri
        bool isErrLine = false; std::string errMsg;
        for (auto& e : errors) if (e.line == i) { isErrLine = true; errMsg = e.msg; break; }
        if (isErrLine) r.drawRect2D((float)textArea.x, (float)y, (float)textArea.w, (float)lineH, Color::fromHex(0x5A2018, 0.6f));
        else if (i == curLine && focused) r.drawRect2D((float)textArea.x, (float)y, (float)textArea.w, (float)lineH, Color::fromHex(0x2A3422, 0.8f));
        // numara
        r.drawText2D(CK_FONT_MONO, (float)(numArea.x + numW - 6), (float)(y + 1),
                     fmt("%d", i + 1), isErrLine ? skin::ErrorRed : Color::fromHex(0x5C6850), 1.0f, CK_ALIGN_RIGHT);
        // kod
        drawLineColored(r, (float)textArea.x + 4, (float)y, lines[i],
                        isErrLine ? skin::ErrorRed : skin::Text);
        // hata alti cizgi (kirmizi dalga yerine duz cizgi - retro)
        if (isErrLine)
            r.drawLine2D((float)textArea.x + 4, (float)(y + lineH - 2), (float)(textArea.x + 4 + r.textSize(CK_FONT_MONO, lines[i]).x),
                         (float)(y + lineH - 2), skin::ErrorRed);
        // imlec
        if (i == curLine && focused && ((int)(blink * 2.2)) % 2 == 0) {
            std::string before = lines[i].substr(0, std::min(curCol, (int)lines[i].size()));
            float cx = (float)textArea.x + 4 + r.textSize(CK_FONT_MONO, before).x;
            r.drawRect2D(cx, (float)y, 2, (float)lineH, skin::Text); } }
    r.clipEnd();
    // durum cubugu: satir:sutun + hata bilgisi
    Rect sb(area.x, area.y + area.h - 16, area.w, 16);
    r.drawRect2D((float)sb.x, (float)sb.y, (float)sb.w, (float)sb.h, skin::PanelDark);
    std::string status = fmt("satir %d, sutun %d  |  %s%s", curLine + 1, curCol + 1,
                             fileLabel.c_str(), dirty ? " *" : "");
    r.drawText2D(CK_FONT_SMALL, (float)(sb.x + 6), (float)(sb.y + 2), status, skin::TextDim);
    if (!errors.empty()) {
        std::string msg = fmt("HATA: %s", errors[0].msg.c_str());
        r.drawText2D(CK_FONT_SMALL, (float)(sb.x + sb.w - r.textSize(CK_FONT_SMALL, msg).x - 6), (float)(sb.y + 2),
                     msg, skin::ErrorRed); }
    // odak alma
    if (gui.mousePressed(WMB_LEFT) && gui.mouseIn(area)) focused = true;
    else if (gui.mousePressed(WMB_LEFT) && !gui.mouseIn(area)) focused = false;
    return dirty; }

} // namespace ck
