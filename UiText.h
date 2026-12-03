#pragma once

#include <juce_core/juce_core.h>

// Textos com acento: gravados como UTF-8 por sequencias \u (o arquivo continua so com ASCII),
// o que evita problemas de codificacao no Visual Studio.
// Uso: uiText (RDEQ_TXT ("gr\u00e1fico"))
#define RDEQ_TXT(s) reinterpret_cast<const char*> (u8 ## s)

inline juce::String uiText (const char* utf8)
{
    return juce::String::fromUTF8 (utf8);
}
