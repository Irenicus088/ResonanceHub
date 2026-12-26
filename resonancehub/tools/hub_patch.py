# Resonance Hub (P3LAY, GPL-3.0): pasa al sistema de idiomas del propio mod los textos que el autor dejo fijos en ingles.
# La clave del json ES el texto ingles: TL("English") / TLF("English {}", ...). Lo que no este en <idioma>.json sale en ingles.
# Alcance: pestana ShadowMask, su indicador en pantalla, ajustes, tarjeta del resumen, barra de estado y editor avanzado.
# Uso: python hub_patch.py <src> <es.json>
import json, os, re, sys
SRC, ES = sys.argv[1], json.load(open(sys.argv[2], encoding='utf-8-sig'))
bad = []
used = set()
LIT = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
unesc = lambda s: re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), s)
rd = lambda f: open(os.path.join(SRC, f), encoding='utf-8-sig').read().replace('\r\n', '\n')
def wr(f, t): open(os.path.join(SRC, f), 'w', encoding='utf-8', newline='\n').write(t)
def sub(t, a, b, what, n=1):
    if t.count(a) != n: bad.append(f'{what}: esperaba {n}, hay {t.count(a)}')
    return t.replace(a, b)
def span(t, start, what):
    a = t.find(start)
    if a < 0: bad.append('no encontre ' + what); return 0, 0
    b = re.search(r'\n    }\n', t[a:])
    return a, a + b.end()
def wrap(t, skip=lambda line, lit, pre: False):
    out = []
    for line in t.split('\n'):
        if 'log::' in line or '#include' in line:
            out.append(line); continue
        r, pos = [], 0
        for m in LIT.finditer(line):
            k = unesc(m.group(1)); pre = line[pos:m.start()]
            if k not in ES or re.fullmatch(r'[a-z]+\.[a-z_0-9.]+', k) or skip(line, k, line[:m.start()]): continue  # (claves del autor: ya las traduce el)
            if re.search(r'Tr\("[^"]*", $', line[:m.start()]): continue
            f = re.search(r'std::format\($', pre)
            if f: r.append(pre[:f.start()] + 'TLF(' + m.group(0))
            else: r.append(pre + 'TL(' + m.group(0) + ')')
            pos = m.end(); used.add(k)
        r.append(line[pos:]); out.append(''.join(r))
    return '\n'.join(out)

# 1) Localization.h
t = rd('Localization.h')
t = sub(t, '            _strings = std::move(next);\n', '            _retired.push_back(std::move(_strings));  // TL() pointers already handed out stay valid\n            _strings = std::move(next);\n', 'Load')
t = sub(t, '    private:\n        static void LoadFileInto', '''        // The English text itself is the key; without a translation the same text comes back.
        [[nodiscard]] const char* Raw(const char* a_text) const
        {
            if (!a_text) return "";
            std::scoped_lock lock(_mutex);
            if (auto it = _strings.find(std::string(a_text)); it != _strings.end() && !it->second.empty()) {
                return it->second.c_str();
            }
            return a_text;
        }

    private:
        static void LoadFileInto''', 'private')
t = sub(t, '        std::unordered_map<std::string, std::string> _strings;\n    };\n', '''        std::unordered_map<std::string, std::string> _strings;
        std::list<std::unordered_map<std::string, std::string>> _retired;
    };

    [[nodiscard]] inline const char* TL(const char* a_text)
    {
        return Localization::GetSingleton().Raw(a_text);
    }

    template <class... Args>
    [[nodiscard]] std::string TLF(const char* a_fmt, const Args&... a_args)
    {
        try {
            return std::vformat(TL(a_fmt), std::make_format_args(a_args...));
        } catch (const std::format_error&) {
            return std::vformat(a_fmt, std::make_format_args(a_args...));
        }
    }
''', 'fin de clase')
t = sub(t, '#pragma once\n', '#pragma once\n\n#include <format>\n#include <list>\n', 'pragma')
wr('Localization.h', t)

# 2) indicador en pantalla
f = 'ShadowMaskHudOverlay.cpp'; t = rd(f)
t = sub(t, '#include "Config.h"\n', '#include "Config.h"\n#include "Localization.h"\n', f)
t = sub(t, 'holdName.empty() ? "Hold" : holdName', 'TL(holdName.empty() ? "Hold" : holdName.c_str())', 'holdName', 2)
# el nombre de quien te observa pasa a otra linea si no cabe (en otros idiomas es mas largo)
t = sub(t, '                    UI::SameLine(std::max(140.0f * scale, UI::GetWindowContentRegionMax().x - ow));\n',
        '                    const float obsX = std::max(140.0f * scale, UI::GetWindowContentRegionMax().x - ow);\n'
        '                    if (UI::CalcTextSize(leftFoot.c_str()).x + 24.0f * scale <= obsX) UI::SameLine(obsX);\n', 'observador')
t = wrap(t, lambda line, k, pre: 'holdName.empty()' in pre and k == 'Hold')
wr(f, t)

# 3) HubUI.cpp
f = 'HubUI.cpp'; t = rd(f)
a, b = span(t, '    void HubUI::DrawShadowMaskTab()', 'DrawShadowMaskTab'); s = t[a:b]
s = wrap(s, lambda line, k, pre: bool(re.search(r'case \d+: return $|default: return $|!= $', pre)))
s = sub(s, 'disFac.c_str()', 'TL(disFac.c_str())', 'disFac.c_str', 2)
s = sub(s, 'secGuild.c_str()', 'TL(secGuild.c_str())', 'secGuild.c_str')
s = sub(s, ': curHold.c_str()', ': TL(curHold.c_str())', 'curHold')
s = sub(s, 'hr.hold.c_str()', 'TL(hr.hold.c_str())', 'hold')
s = sub(s, 'item.slotLabel.c_str()', 'TL(item.slotLabel.c_str())', 'slot')
s = sub(s, 'static constexpr const char* kSmHudPositions[]', 'const char* const kSmHudPositions[]', 'posiciones')
for w in ('170', '205', '175'): s = sub(s, f'ImVec2({w}.0f, 34.0f)', 'ImVec2(0.0f, 34.0f)', 'ancho ' + w)
left = [k for k in map(unesc, LIT.findall(re.sub(r'TLF?\("(?:[^"\\]|\\.)*"', '', s))) if ' ' in k.strip() and re.search('[A-Za-z]{3}', k)]
left = [k for k in left if k not in ES and 'Data\\' not in k]
if left: print('AVISO, textos de ShadowMask sin traducir:', left)
t = t[:a] + s + t[b:]
a, b = span(t, '    void HubUI::DrawSettingsTab()', 'DrawSettingsTab'); s = wrap(t[a:b])
s = sub(s, 'static constexpr const char* kThemeLabels[]', 'const char* const kThemeLabels[]', 'temas')
s = sub(s, 'static const char* kRenderModes[]', 'const char* const kRenderModes[]', 'render')
s = sub(s, 'static constexpr const char* kSmHudPositionsSet[]', 'const char* const kSmHudPositionsSet[]', 'posiciones 2')
t = t[:a] + s + t[b:]
a, b = span(t, '    void HubUI::DrawOverviewTab()', 'DrawOverviewTab'); s = wrap(t[a:b], lambda l, k, pre: k != '  (Resonance Hub Integrated)')
s = sub(s, 'UI::TextWrapped("%s", m.subtitle);', 'UI::TextWrapped("%s", TL(m.subtitle));', 'subtitulo')
t = t[:a] + s + t[b:]
a, b = span(t, '    void HubUI::DrawAdvancedJsonEditor(', 'DrawAdvancedJsonEditor'); s = wrap(t[a:b])
s = sub(s, 'PrettyJsonKey(k)', 'TLKey(k)', 'claves', 2); s = sub(s, 'PrettyJsonKey(sk)', 'TLKey(sk)', 'secciones')
t = t[:a] + s + t[b:]
t = sub(t, '            return out;\n        }\n    }\n', '''            return out;
        }

        std::string TLKey(const std::string& a_key)
        {
            return TL(PrettyJsonKey(a_key).c_str());
        }
    }
''', 'TLKey')
wr(f, t)

# 4) barra de estado
f = 'SuiteController.cpp'; t = rd(f)
t = sub(t, '#include "SuiteController.h"\n', '#include "SuiteController.h"\n#include "Localization.h"\n', f)
L = t.split('\n')
for i, l in enumerate(L):
    if 'SetLastStatus(' in l or 'std::format("[{}] Dispatched' in l or 'ok ? "Executed"' in l: L[i] = wrap(l)
wr(f, '\n'.join(L))

if bad: sys.exit('ERROR (el codigo del autor cambio):\n  ' + '\n  '.join(bad))
print('textos pasados al idioma:', len(used))
