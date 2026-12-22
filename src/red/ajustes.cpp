#include <Preferences.h>
#include "ajustes.h"

#define ESPACIO "avisador"

ajustes_t ajustes_leer(void)
{
    ajustes_t a;
    Preferences p;
    if (!p.begin(ESPACIO, true)) return a;    // todavía no hay nada guardado
    a.ssid = p.getString("ssid", "");
    a.clave = p.getString("clave", "");
    a.telegram_token = p.getString("token", "");
    a.telegram_chat = p.getString("chat", "");
    p.end();
    return a;
}

bool ajustes_guardar(const ajustes_t *a)
{
    Preferences p;
    if (!p.begin(ESPACIO, false)) return false;
    bool ok = p.putString("ssid", a->ssid) == a->ssid.length();
    ok = p.putString("clave", a->clave) == a->clave.length() && ok;
    ok = p.putString("token", a->telegram_token) == a->telegram_token.length() && ok;
    ok = p.putString("chat", a->telegram_chat) == a->telegram_chat.length() && ok;
    p.end();
    return ok;
}
