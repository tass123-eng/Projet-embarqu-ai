/* TEP Boards for Proteus - Preferences: the Arduino-ESP32 Preferences API (namespaces of keys) kept in the board's EEPROM (4 KB,
 * which Proteus keeps between runs). Records: [0xA5][size][hash of namespace + key (16 bits)][type][data]; a removed record is
 * marked 0x5A. Up to 64 bytes of data per key.
 * The Engineering Projects - www.TheEngineeringProjects.com - MIT licence.
 */
#ifndef TEP_PREFERENCES_H
#define TEP_PREFERENCES_H

#include <Arduino.h>

typedef enum { PT_I8, PT_U8, PT_I16, PT_U16, PT_I32, PT_U32, PT_I64, PT_U64, PT_STR, PT_BLOB, PT_INVALID } PreferenceType;

class Preferences {
public:
    bool begin(const char *name, bool readOnly = false, const char *partition_label = NULL);
    void end() { _open = false; }
    bool clear();
    bool remove(const char *key);
    size_t putChar(const char *key, int8_t value) { return put(key, PT_I8, &value, 1); }
    size_t putUChar(const char *key, uint8_t value) { return put(key, PT_U8, &value, 1); }
    size_t putShort(const char *key, int16_t value) { return put(key, PT_I16, &value, 2); }
    size_t putUShort(const char *key, uint16_t value) { return put(key, PT_U16, &value, 2); }
    size_t putInt(const char *key, int32_t value) { return put(key, PT_I32, &value, 4); }
    size_t putUInt(const char *key, uint32_t value) { return put(key, PT_U32, &value, 4); }
    size_t putLong(const char *key, int32_t value) { return put(key, PT_I32, &value, 4); }
    size_t putULong(const char *key, uint32_t value) { return put(key, PT_U32, &value, 4); }
    size_t putLong64(const char *key, int64_t value) { return put(key, PT_I64, &value, 8); }
    size_t putULong64(const char *key, uint64_t value) { return put(key, PT_U64, &value, 8); }
    size_t putFloat(const char *key, float value) { return put(key, PT_BLOB, &value, 4); }
    size_t putDouble(const char *key, double value) { return put(key, PT_BLOB, &value, sizeof value); }
    size_t putBool(const char *key, bool value) { uint8_t v = value; return put(key, PT_U8, &v, 1); }
    size_t putString(const char *key, const char *value) { return put(key, PT_STR, value, strlen(value) + 1); }
    size_t putString(const char *key, const String &value) { return putString(key, value.c_str()); }
    size_t putBytes(const char *key, const void *value, size_t len) { return put(key, PT_BLOB, value, len); }
    bool isKey(const char *key) { return find(key) >= 0; }
    PreferenceType getType(const char *key);
    int8_t getChar(const char *key, int8_t defaultValue = 0) { get(key, &defaultValue, 1); return defaultValue; }
    uint8_t getUChar(const char *key, uint8_t defaultValue = 0) { get(key, &defaultValue, 1); return defaultValue; }
    int16_t getShort(const char *key, int16_t defaultValue = 0) { get(key, &defaultValue, 2); return defaultValue; }
    uint16_t getUShort(const char *key, uint16_t defaultValue = 0) { get(key, &defaultValue, 2); return defaultValue; }
    int32_t getInt(const char *key, int32_t defaultValue = 0) { get(key, &defaultValue, 4); return defaultValue; }
    uint32_t getUInt(const char *key, uint32_t defaultValue = 0) { get(key, &defaultValue, 4); return defaultValue; }
    int32_t getLong(const char *key, int32_t defaultValue = 0) { get(key, &defaultValue, 4); return defaultValue; }
    uint32_t getULong(const char *key, uint32_t defaultValue = 0) { get(key, &defaultValue, 4); return defaultValue; }
    int64_t getLong64(const char *key, int64_t defaultValue = 0) { get(key, &defaultValue, 8); return defaultValue; }
    uint64_t getULong64(const char *key, uint64_t defaultValue = 0) { get(key, &defaultValue, 8); return defaultValue; }
    float getFloat(const char *key, float defaultValue = NAN) { get(key, &defaultValue, 4); return defaultValue; }
    double getDouble(const char *key, double defaultValue = NAN) { get(key, &defaultValue, sizeof defaultValue); return defaultValue; }
    bool getBool(const char *key, bool defaultValue = false) { uint8_t v = defaultValue; get(key, &v, 1); return v != 0; }
    size_t getString(const char *key, char *value, size_t maxLen);
    String getString(const char *key, const String &defaultValue = String());
    size_t getBytesLength(const char *key);
    size_t getBytes(const char *key, void *buf, size_t maxLen);
    size_t freeEntries();

private:
    uint16_t _ns = 0;
    bool _open = false, _readOnly = false;
    uint16_t hash(const char *key) const;
    int find(const char *key) const;                               /* the record's address, or -1 */
    size_t put(const char *key, uint8_t type, const void *data, size_t len);
    bool get(const char *key, void *out, size_t len);
    int endOfRecords() const;
    void compact();
};

#endif
