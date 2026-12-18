/* TEP Boards for Proteus - Preferences (see Preferences.h).
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#include "Preferences.h"
#include <avr/eeprom.h>

#define P_FIRST 16                                                 /* EEPROM 0..15 stay for the sketch's own use */
#define P_END 4096
#define P_LIVE 0xA5
#define P_DEAD 0x5A
#define P_HEAD 5                                                   /* mark, size, hash (2), type */

static uint8_t rd(int a) { return eeprom_read_byte((const uint8_t *)a); }
static void wr(int a, uint8_t v) { eeprom_update_byte((uint8_t *)a, v); }

static uint16_t fnv(const char *s, uint16_t h)
{
    uint32_t x = h ? h : 2166136261UL;
    while (*s) { x ^= (uint8_t)*s++; x *= 16777619UL; }
    return (uint16_t)(x ^ (x >> 16));
}

bool Preferences::begin(const char *name, bool readOnly, const char *partition_label)
{
    (void)partition_label;
    if (!name || strlen(name) > 15) return false;
    _ns = fnv(name, 0); _readOnly = readOnly; _open = true;
    return true;
}

uint16_t Preferences::hash(const char *key) const { return fnv(key, _ns ? _ns : 1); }

int Preferences::endOfRecords() const
{
    int a = P_FIRST;
    while (a + P_HEAD <= P_END) {
        const uint8_t m = rd(a);
        if (m != P_LIVE && m != P_DEAD) break;
        a += P_HEAD + rd(a + 1);
    }
    return a;
}

int Preferences::find(const char *key) const
{
    if (!_open || !key) return -1;
    const uint16_t h = hash(key);
    int a = P_FIRST;
    while (a + P_HEAD <= P_END) {
        const uint8_t m = rd(a);
        if (m != P_LIVE && m != P_DEAD) break;
        if (m == P_LIVE && rd(a + 2) == (uint8_t)h && rd(a + 3) == (uint8_t)(h >> 8)) return a;
        a += P_HEAD + rd(a + 1);
    }
    return -1;
}

void Preferences::compact()                                         /* drop the removed records */
{
    int src = P_FIRST, dst = P_FIRST;
    while (src + P_HEAD <= P_END) {
        const uint8_t m = rd(src);
        if (m != P_LIVE && m != P_DEAD) break;
        const int size = P_HEAD + rd(src + 1);
        if (m == P_LIVE) { if (dst != src) for (int k = 0; k < size; ++k) wr(dst + k, rd(src + k)); dst += size; }
        src += size;
    }
    if (dst < P_END) wr(dst, 0xFF);
}

size_t Preferences::put(const char *key, uint8_t type, const void *data, size_t len)
{
    if (!_open || _readOnly || !key || len > 64) return 0;
    const int old = find(key);
    if (old >= 0 && rd(old + 1) == len && rd(old + 4) == type) {   /* same size: write in place */
        for (size_t k = 0; k < len; ++k) wr(old + P_HEAD + k, ((const uint8_t *)data)[k]);
        return len;
    }
    if (old >= 0) wr(old, P_DEAD);
    int a = endOfRecords();
    if (a + P_HEAD + (int)len + 1 > P_END) { compact(); a = endOfRecords(); }
    if (a + P_HEAD + (int)len + 1 > P_END) return 0;
    const uint16_t h = hash(key);
    for (size_t k = 0; k < len; ++k) wr(a + P_HEAD + k, ((const uint8_t *)data)[k]);
    wr(a + 1, (uint8_t)len); wr(a + 2, (uint8_t)h); wr(a + 3, (uint8_t)(h >> 8)); wr(a + 4, type);
    if (a + P_HEAD + (int)len < P_END) wr(a + P_HEAD + len, 0xFF);
    wr(a, P_LIVE);
    return len;
}

bool Preferences::get(const char *key, void *out, size_t len)
{
    const int a = find(key);
    if (a < 0) return false;
    const size_t n = rd(a + 1);
    for (size_t k = 0; k < len && k < n; ++k) ((uint8_t *)out)[k] = rd(a + P_HEAD + k);
    return true;
}

bool Preferences::remove(const char *key)
{
    if (_readOnly) return false;
    const int a = find(key);
    if (a < 0) return false;
    wr(a, P_DEAD);
    return true;
}

bool Preferences::clear()                                           /* remove every key of this namespace's ... all keys */
{
    if (!_open || _readOnly) return false;
    int a = P_FIRST;
    while (a + P_HEAD <= P_END) {
        const uint8_t m = rd(a);
        if (m != P_LIVE && m != P_DEAD) break;
        a += P_HEAD + rd(a + 1);
    }
    wr(P_FIRST, 0xFF);                                             /* (the hash does not keep the namespace apart: all go) */
    return true;
}

PreferenceType Preferences::getType(const char *key)
{
    const int a = find(key);
    return a < 0 ? PT_INVALID : (PreferenceType)rd(a + 4);
}

size_t Preferences::getString(const char *key, char *value, size_t maxLen)
{
    const int a = find(key);
    if (a < 0 || !maxLen) return 0;
    size_t n = rd(a + 1);
    if (n > maxLen) n = maxLen;
    for (size_t k = 0; k < n; ++k) value[k] = (char)rd(a + P_HEAD + k);
    value[n - 1] = 0;
    return n;
}

String Preferences::getString(const char *key, const String &defaultValue)
{
    char b[65];
    return getString(key, b, sizeof b) ? String(b) : defaultValue;
}

size_t Preferences::getBytesLength(const char *key) { const int a = find(key); return a < 0 ? 0 : rd(a + 1); }

size_t Preferences::getBytes(const char *key, void *buf, size_t maxLen)
{
    const int a = find(key);
    if (a < 0) return 0;
    size_t n = rd(a + 1);
    if (n > maxLen) n = maxLen;
    for (size_t k = 0; k < n; ++k) ((uint8_t *)buf)[k] = rd(a + P_HEAD + k);
    return n;
}

size_t Preferences::freeEntries() { return (size_t)((P_END - endOfRecords()) / 16); }
