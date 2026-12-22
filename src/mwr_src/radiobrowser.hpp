#pragma once
#include <cJSON.h>

#include <Arduino.h>
#include <NetworkClient.h>
#include <NetworkClientSecure.h>
#include <SD_MMC.h>
#include <WiFi.h>
#include <algorithm>
#include <atomic>
#include <ctype.h>
#include <mutex>
#include <time.h>
#include <unordered_set>
#include <vector>

class RadioBrowserSync {
  private:
    struct CountryJob {
        char     code[8] = {0};
        char     fileName[48] = {0};
        uint16_t maxStations = 0; // 0 = uncapped
    };

    struct LangTerm {
        const char* term;
        bool        exact; // true -> bylanguageexact (avoids false substring matches)
    };

    struct LangGroup {
        const char*     fileName;
        const char*     label;
        const LangTerm* terms;
        size_t          termCount;
    };

    struct BufferedReader {
        NetworkClient* client = nullptr;
        uint8_t        rawBuf[1024];
        int            rawPos = 0;
        int            rawLen = 0;
        bool           isChunked = false;
        size_t         chunkRem = 0;
        bool           eof = false;
        uint32_t       idleTimeoutMs = 12000;

        explicit BufferedReader(NetworkClient* c) : client(c) {}

        int rawByte() {
            if (eof) return -1;
            if (rawPos >= rawLen) {
                uint32_t deadline = millis() + idleTimeoutMs;
                while (millis() < deadline) {
                    int avail = client->available();
                    if (avail > 0) {
                        int toRead = (avail > (int)sizeof(rawBuf)) ? (int)sizeof(rawBuf) : avail;
                        int n = client->read(rawBuf, toRead);
                        if (n > 0) {
                            rawPos = 0;
                            rawLen = n;
                            break;
                        }
                    }
                    if (!client->connected()) {
                        eof = true;
                        return -1;
                    }
                    vTaskDelay(pdMS_TO_TICKS(2));
                }
                if (rawPos >= rawLen) {
                    eof = true;
                    return -1;
                }
            }
            return rawBuf[rawPos++];
        }

        bool readHeaderLine(char* out, size_t maxLen) {
            size_t len = 0;
            while (true) {
                int c = rawByte();
                if (c < 0) {
                    out[len] = '\0';
                    return len > 0;
                }
                if (c == '\n') {
                    out[len] = '\0';
                    return true;
                }
                if (c != '\r' && len + 1 < maxLen) {
                    out[len++] = (char)c;
                }
            }
        }

        int nextByte() {
            if (eof) return -1;
            if (!isChunked) return rawByte();

            if (chunkRem == 0) {
                int c = rawByte();
                while (c == '\r' || c == '\n') c = rawByte();
                if (c < 0) {
                    eof = true;
                    return -1;
                }

                size_t sz = 0;
                bool   gotHex = false;
                while (c >= 0 && c != '\n') {
                    if (c >= '0' && c <= '9') {
                        sz = (sz << 4) | (size_t)(c - '0');
                        gotHex = true;
                    } else if (c >= 'a' && c <= 'f') {
                        sz = (sz << 4) | (size_t)(c - 'a' + 10);
                        gotHex = true;
                    } else if (c >= 'A' && c <= 'F') {
                        sz = (sz << 4) | (size_t)(c - 'A' + 10);
                        gotHex = true;
                    } else if (c == ';' || c == ' ' || c == '\r') {
                        while (c >= 0 && c != '\n') c = rawByte();
                        break;
                    }
                    c = rawByte();
                }
                if (!gotHex || sz == 0) {
                    eof = true;
                    return -1;
                }
                chunkRem = sz;
            }
            chunkRem--;
            return rawByte();
        }
    };

    struct LogoJob {
        char stationName[96] = {0};
        char streamUrl[320] = {0};
    };

    static constexpr const char* kStationsDir = "/Stations";
    static constexpr const char* kConfigPath  = "/Stations/sync_config.txt";
    static constexpr const char* kStatePath   = "/Stations/sync_state.txt";

    static constexpr const char* kMirrors[4] = {
        "de1.api.radio-browser.info",
        "de2.api.radio-browser.info",
        "fi1.api.radio-browser.info",
        "all.api.radio-browser.info"
    };

    std::atomic<bool>     m_running{false};
    std::atomic<bool>     m_logoRunning{false};
    std::atomic<bool>     m_completedFlag{false};
    std::atomic<bool>     m_logoReadyFlag{false};
    std::atomic<bool>     m_statusDirty{false};
    std::atomic<bool>     m_infoDirty{false};
    std::atomic<int64_t>  m_lastSyncEpoch{0};
    std::atomic<uint32_t> m_serverStations{0};
    std::atomic<uint32_t> m_syncedStations{0};
    bool                  m_modeAll = true;
    bool                  m_fetchLogos = true;
    uint32_t              m_intervalHours = 24; // Daily overnight auto-refresh
    uint16_t              m_minStations = 1;    // Fetch every available country on radio-browser.info
    uint16_t              m_maxPerCountry = 0;  // 0 = uncapped (fetch all working stations)
    uint32_t              m_lastAttemptMs = 0;
    std::mutex            m_statusMutex;
    char                  m_statusMsg[128] = "Idle";
    char                  m_triggerReason[48] = "Manual";
    LogoJob               m_logoJob;
    std::vector<uint32_t> m_logoTried;

    void setStatus(const char* fmt, ...) {
        std::lock_guard<std::mutex> lock(m_statusMutex);
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(m_statusMsg, sizeof(m_statusMsg), fmt, ap);
        va_end(ap);
        m_statusDirty.store(true);
    }

    static bool containsICase(const char* haystack, const char* needle) {
        if (!haystack || !needle || !*needle) return false;
        size_t nLen = strlen(needle);
        for (const char* p = haystack; *p; p++) {
            size_t i = 0;
            while (i < nLen && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) { i++; }
            if (i == nLen) return true;
        }
        return false;
    }

    static uint32_t fnv1aHash(const char* s) {
        uint32_t h = 2166136261u;
        while (*s) {
            h ^= (uint8_t)(*s++);
            h *= 16777619u;
        }
        return h;
    }

    static int hexVal(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }

    static void urlEncode(const char* src, char* dst, size_t maxLen) {
        static constexpr char kHex[] = "0123456789ABCDEF";
        size_t                j = 0;
        for (size_t i = 0; src && src[i] && j + 4 < maxLen; i++) {
            unsigned char c = (unsigned char)src[i];
            if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                dst[j++] = (char)c;
            } else {
                dst[j++] = '%';
                dst[j++] = kHex[(c >> 4) & 0x0F];
                dst[j++] = kHex[c & 0x0F];
            }
        }
        dst[j] = '\0';
    }

    static bool isSafeFilename(const char* name) {
        if (!name || name[0] == '\0') return false;
        for (const char* p = name; *p; p++) {
            char c = *p;
            if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '\"' || c == '<' || c == '>' || c == '|') {
                return false;
            }
        }
        return true;
    }

    static void sanitizeCountryFileName(const char* iso, const char* rawName, char* out, size_t maxLen) {
        if (strcasecmp(iso, "IN") == 0) {
            snprintf(out, maxLen, "INDIA");
            return;
        }
        if (strcasecmp(iso, "US") == 0) {
            snprintf(out, maxLen, "US");
            return;
        }
        if (strcasecmp(iso, "GB") == 0) {
            snprintf(out, maxLen, "UK");
            return;
        }
        if (strcasecmp(iso, "AE") == 0) {
            snprintf(out, maxLen, "UAE");
            return;
        }

        const char* src = rawName;
        if (strncasecmp(src, "The ", 4) == 0) src += 4;

        size_t len = 0;
        bool   prevUnderscore = false;
        for (; *src && len + 1 < maxLen && len < 36; src++) {
            unsigned char c = (unsigned char)*src;
            if (c == ',' || c == '(') break; // Keep clean short country name
            if (isalnum(c)) {
                out[len++] = (char)toupper(c);
                prevUnderscore = false;
            } else if (c == ' ' || c == '-' || c == '_') {
                if (len > 0 && !prevUnderscore) {
                    out[len++] = '_';
                    prevUnderscore = true;
                }
            }
        }
        while (len > 0 && out[len - 1] == '_') len--;
        out[len] = '\0';

        if (len < 2 || strcasecmp(out, "AIR") == 0) {
            snprintf(out, maxLen, "COUNTRY_%s", iso);
        }
    }

    static const char* findJsonKey(const char* obj, const char* key) {
        size_t      kLen = strlen(key);
        const char* p = obj;
        bool        inStr = false;
        bool        esc = false;
        while (*p) {
            if (inStr) {
                if (esc) {
                    esc = false;
                } else if (*p == '\\') {
                    esc = true;
                } else if (*p == '\"') {
                    inStr = false;
                }
                p++;
                continue;
            }
            if (*p == '\"') {
                const char* start = p + 1;
                if (strncmp(start, key, kLen) == 0 && start[kLen] == '\"') {
                    const char* q = start + kLen + 1;
                    while (*q == ' ' || *q == '\t') q++;
                    if (*q == ':') {
                        q++;
                        while (*q == ' ' || *q == '\t') q++;
                        return q;
                    }
                }
                inStr = true;
            }
            p++;
        }
        return nullptr;
    }

    static bool extractJsonString(const char* obj, const char* key, char* out, size_t maxLen, bool isUrl) {
        out[0] = '\0';
        const char* p = findJsonKey(obj, key);
        if (!p || *p != '\"') return false;
        p++;

        size_t len = 0;
        while (*p && *p != '\"') {
            char ch = *p++;
            if (ch == '\\' && *p) {
                char e = *p++;
                if (e == '\"') {
                    ch = isUrl ? ' ' : '\'';
                } else if (e == '/') {
                    ch = '/';
                } else if (e == '\\') {
                    ch = isUrl ? '/' : ' ';
                } else if (e == 'n' || e == 'r' || e == 't') {
                    ch = ' ';
                } else if (e == 'u' && p[0] && p[1] && p[2] && p[3]) {
                    int h0 = hexVal(p[0]), h1 = hexVal(p[1]), h2 = hexVal(p[2]), h3 = hexVal(p[3]);
                    p += 4;
                    if (h0 == 0 && h1 == 0 && h2 >= 0 && h3 >= 0) {
                        int code = (h2 << 4) | h3;
                        if (code >= 0x20 && code <= 0x7E && code != '\"' && code != '\\') {
                            ch = (char)code;
                        } else {
                            ch = ' ';
                        }
                    } else {
                        ch = ' ';
                    }
                } else {
                    ch = ' ';
                }
            }

            if ((uint8_t)ch < 0x20 || ch == '\"' || ch == '\\') {
                if (isUrl) continue;
                ch = ' ';
            }
            if (len + 1 < maxLen) {
                if (!isUrl && ch == ' ' && (len == 0 || out[len - 1] == ' ')) continue;
                out[len++] = ch;
            }
        }
        while (len > 0 && out[len - 1] == ' ') len--;
        out[len] = '\0';
        return len > 0;
    }

    static int32_t extractJsonInt(const char* obj, const char* key, int32_t defVal) {
        const char* p = findJsonKey(obj, key);
        if (!p) return defVal;
        if (*p == '\"') p++;
        if (*p != '-' && !isdigit((unsigned char)*p)) return defVal;
        return (int32_t)strtol(p, nullptr, 10);
    }

    struct AirCandidate {
        char name[68] = {0};
        char url[320] = {0};
    };

    static bool isOfficialAirUrl(const char* url) {
        if (!url || !*url) return false;
        return containsICase(url, "air.pc.cdn.bitgravity.com") ||
               containsICase(url, "airhlspush.pc.cdn.bitgravity.com") ||
               containsICase(url, "radio.wavespb.com") ||
               containsICase(url, "d3r9rhourdc02u.cloudfront.net/assets/radio/air") ||
               containsICase(url, "d3hrxqn1tritdh.cloudfront.net") ||
               containsICase(url, "d1cvqgmbcpg5yn.cloudfront.net");
    }

    static bool isAirNamePattern(const char* name) {
        if (!name || !*name) return false;
        if (containsICase(name, "akashvani") || containsICase(name, "akashwani") ||
            containsICase(name, "aakashvani") || containsICase(name, "all india radio") ||
            containsICase(name, "vividh bhar") || containsICase(name, "vividhbhar") ||
            containsICase(name, "fm rainbow") || containsICase(name, "fmrainbow") ||
            containsICase(name, "fm-rainbow") || containsICase(name, "fm gold") ||
            containsICase(name, "fmgold") || containsICase(name, "fm-gold") ||
            containsICase(name, "amruthavarshini") || containsICase(name, "amrutvarshini") ||
            containsICase(name, "ananthapuri")) return true;
        return (strncasecmp(name, "AIR ", 4) == 0 || strncasecmp(name, "AIR-", 4) == 0 ||
                strncasecmp(name, "AIR_", 4) == 0 || strncasecmp(name, "AIRTELUGU", 9) == 0 ||
                strncasecmp(name, "AIRTAMIL", 8) == 0 || strncasecmp(name, "AIRMALAYALAM", 12) == 0 ||
                strncasecmp(name, "VBS ", 4) == 0 || strncasecmp(name, "VB ", 3) == 0 ||
                strcasecmp(name, "raagam") == 0);
    }

    static bool isDedicatedAirStation(const char* name, const char* url) {
        return isOfficialAirUrl(url) || isAirNamePattern(name);
    }

    static bool hasCleanAirName(const char* name) {
        if (!isAirNamePattern(name)) return false;
        size_t asciiAlnum = 0;
        for (const char* p = name; *p; p++) {
            if ((unsigned char)*p < 0x80 && isalnum((unsigned char)*p)) asciiAlnum++;
        }
        return asciiAlnum >= 4;
    }

    static String extractAirUrlKey(const char* url) {
        String s(url ? url : "");
        s.toLowerCase();
        s.trim();
        if (s.startsWith("https://")) s = s.substring(8);
        else if (s.startsWith("http://")) s = s.substring(7);
        int q = s.indexOf("?");
        if (q > 0) s = s.substring(0, q);
        if (s.indexOf("pbaudioragam") >= 0) return "pbaudioragam";
        int pb = s.indexOf("pbaudio");
        if (pb >= 0 && pb + 7 < (int)s.length() && isdigit((unsigned char)s[pb + 7])) {
            String id = "pbaudio";
            for (int i = pb + 7; i < (int)s.length() && isdigit((unsigned char)s[i]) && id.length() < 11; i++) {
                id += s[i];
            }
            return id;
        }
        int pos = 0;
        while (pos < (int)s.length()) {
            int sl = s.indexOf("/", pos);
            if (sl < 0) sl = s.length();
            String seg = s.substring(pos, sl);
            int dot = seg.indexOf(".");
            if (dot > 0) seg = seg.substring(0, dot);
            if (seg.length() == 16) {
                bool allHex = true;
                for (int i = 0; i < 16; i++) {
                    if (!isxdigit((unsigned char)seg[i])) { allHex = false; break; }
                }
                if (allHex) return "hex:" + seg;
            }
            pos = sl + 1;
        }
        return s;
    }

    static String extractAirChanKey(const char* rawName) {
        if (!rawName || !*rawName) return "";
        String low(rawName);
        low.toLowerCase();
        low.replace("vividhbharathi", " vividh ");
        low.replace("vividhbharati",  " vividh ");
        low.replace("fmrainbow",      " rainbow ");
        low.replace("fmgold",         " gold ");
        low.replace("akashvani",      " ");
        low.replace("akashwani",      " ");
        low.replace("aakashvani",     " ");
        low.replace("airtelugu",      " telugu ");
        low.replace("airtamil",       " tamil ");
        low.replace("airmalayalam",   " malayalam ");
        low.replace("maduraifm",      " madurai ");
        if (low.indexOf("news") >= 0)        return "type:news";
        if (low.indexOf("raagam") >= 0)      return "type:raagam";
        if (low.indexOf("amrut") >= 0)       return "type:amrut";
        if (low.indexOf("asmita") >= 0)      return "type:asmita";
        if (low.indexOf("maitree") >= 0)     return "type:maitree";
        if (low.indexOf("ananthapuri") >= 0) return "type:ananthapuri";
        bool isGold    = (low.indexOf("gold") >= 0);
        bool isRainbow = (low.indexOf("rainbow") >= 0 || low.indexOf("kaamanbilu") >= 0);
        bool isVbs     = (low.indexOf("vividh") >= 0 || low.indexOf("vbs") >= 0 ||
                          low.startsWith("vb ") || low.indexOf(" vb ") >= 0);
        std::vector<String> toks;
        String cur;
        auto pushTok = [&]() {
            if (cur.length() == 0) return;
            if (isdigit((unsigned char)cur[0]) || (cur.startsWith("am") && cur.length() > 2 && isdigit((unsigned char)cur[2]))) {
                cur = ""; return;
            }
            if (cur == "bangalore" || cur == "bengaluru" || cur == "karnataka" || cur == "kannada") cur = "bengaluru";
            else if (cur == "hyderabad" || cur == "telangana") cur = "hyderabad";
            else if (cur == "vijayawada" || cur == "andhra") cur = "vijayawada";
            else if (cur == "chennai" || cur == "madras" || cur == "tamil") cur = "chennai";
            else if (cur == "mumbai" || cur == "bombay") cur = "mumbai";
            else if (cur == "kolkata" || cur == "calcutta") cur = "kolkata";
            else if (cur == "kodai") cur = "kodaikanal";
            else if (cur == "pondicherry") cur = "puducherry";
            if (cur != "air" && cur != "ait" && cur != "all" && cur != "india" &&
                cur != "radio" && cur != "fm" && cur != "am" && cur != "in" &&
                cur != "main" && cur != "live" && cur != "online" && cur != "service" &&
                cur != "vahini" && cur != "kbps" && cur != "khz" && cur != "gold" &&
                cur != "rainbow" && cur != "kaamanbilu" && cur != "vividh" &&
                cur != "bharati" && cur != "bharti" && cur != "bharathi" &&
                cur != "vbs" && cur != "vb" && cur != "pradesh" && cur != "nadu" &&
                cur != "bihar" && cur != "kumari" && cur != "geetanjali" &&
                cur != "sanchayita" && cur != "real") {
                if (std::find(toks.begin(), toks.end(), cur) == toks.end()) toks.push_back(cur);
            }
            cur = "";
        };
        for (size_t i = 0; i < low.length(); i++) {
            unsigned char c = (unsigned char)low[i];
            if (isalnum(c)) cur += (char)c;
            else pushTok();
        }
        pushTok();
        if (toks.size() > 1) {
            auto rm = [&](const char* w) {
                for (auto it = toks.begin(); it != toks.end() && toks.size() > 1; ) {
                    if (it->equals(w)) it = toks.erase(it); else ++it;
                }
            };
            rm("telugu"); rm("malayalam");
        }
        if ((isGold || isRainbow) && toks.empty()) toks.push_back("delhi");
        std::sort(toks.begin(), toks.end(), [](const String& a, const String& b) { return a < b; });
        String key = isGold ? "gold:" : (isRainbow ? "rainbow:" : (isVbs ? "vbs:" : "main:"));
        for (size_t i = 0; i < toks.size(); i++) {
            if (i > 0) key += "_";
            key += toks[i];
        }
        return key;
    }

    int mergeAirCandidatesIntoAirJson(const std::vector<AirCandidate>& candidates) {
        if (candidates.empty()) return 0;
        const char* dstPath = "/Stations/AIR.json";
        const char* tmpPath = "/Stations/AIR.json.tmp";
        if (!SD_MMC.exists(dstPath)) return 0;
        File rf = SD_MMC.open(dstPath, "r");
        if (!rf) return 0;
        size_t fSize = rf.size();
        if (fSize < 4 || fSize > 512 * 1024) { rf.close(); return 0; }
        char* buf = (char*)ps_malloc(fSize + 1);
        if (!buf) buf = (char*)malloc(fSize + 1);
        if (!buf) { rf.close(); return 0; }
        size_t rd = rf.readBytes(buf, fSize);
        rf.close();
        buf[rd] = 0;
        cJSON* root = cJSON_Parse(buf);
        free(buf);
        if (!root || !cJSON_IsArray(root)) { if (root) cJSON_Delete(root); return 0; }
        std::vector<uint32_t> seenUrl, seenChan;
        cJSON* row = nullptr;
        cJSON_ArrayForEach(row, root) {
            if (!cJSON_IsArray(row) || cJSON_GetArraySize(row) < 4) continue;
            cJSON* jn = cJSON_GetArrayItem(row, 2);
            cJSON* ju = cJSON_GetArrayItem(row, 3);
            if (!cJSON_IsString(jn) || !cJSON_IsString(ju)) continue;
            String uk = extractAirUrlKey(ju->valuestring);
            if (uk.length() > 0) seenUrl.push_back(fnv1aHash(uk.c_str()));
            String ck = extractAirChanKey(jn->valuestring);
            if (ck.length() > 0) seenChan.push_back(fnv1aHash(ck.c_str()));
        }
        std::vector<AirCandidate> toAdd;
        for (const auto& c : candidates) {
            if (!hasCleanAirName(c.name) || !isOfficialAirUrl(c.url)) continue;
            uint32_t uh = fnv1aHash(extractAirUrlKey(c.url).c_str());
            if (std::find(seenUrl.begin(), seenUrl.end(), uh) != seenUrl.end()) continue;
            String ck = extractAirChanKey(c.name);
            uint32_t ch = fnv1aHash(ck.c_str());
            if (ck.length() > 0 && std::find(seenChan.begin(), seenChan.end(), ch) != seenChan.end()) continue;
            seenUrl.push_back(uh);
            if (ck.length() > 0) seenChan.push_back(ch);
            toAdd.push_back(c);
        }
        if (toAdd.empty()) { cJSON_Delete(root); return 0; }
        File wf = SD_MMC.open(tmpPath, FILE_WRITE);
        if (!wf) { cJSON_Delete(root); return 0; }
        wf.print("[\n");
        int written = 0;
        cJSON_ArrayForEach(row, root) {
            if (!cJSON_IsArray(row) || cJSON_GetArraySize(row) < 4) continue;
            cJSON* jn = cJSON_GetArrayItem(row, 2);
            cJSON* ju = cJSON_GetArrayItem(row, 3);
            if (!cJSON_IsString(jn) || !cJSON_IsString(ju)) continue;
            if (written > 0) wf.print(",\n");
            wf.print("  [\"\", \"IN\", "); writeJsonEscaped(wf, jn->valuestring);
            wf.print(", "); writeJsonEscaped(wf, ju->valuestring); wf.print("]");
            written++;
        }
        for (const auto& c : toAdd) {
            if (written > 0) wf.print(",\n");
            wf.print("  [\"\", \"IN\", "); writeJsonEscaped(wf, c.name);
            wf.print(", "); writeJsonEscaped(wf, c.url); wf.print("]");
            written++;
        }
        wf.print("\n]\n");
        wf.flush(); wf.close();
        cJSON_Delete(root);
        if (SD_MMC.exists(dstPath)) SD_MMC.remove(dstPath);
        if (!SD_MMC.rename(tmpPath, dstPath)) { SD_MMC.remove(tmpPath); return 0; }
        return (int)toAdd.size();
    }

    static bool isSupportedCodec(const char* codec) {
        if (!codec || codec[0] == '\0') return true;
        if (strcasecmp(codec, "MP3") == 0) return true;
        if (strcasecmp(codec, "AAC") == 0) return true;
        if (strcasecmp(codec, "AAC+") == 0) return true;
        if (strcasecmp(codec, "OGG") == 0) return true;
        if (strcasecmp(codec, "OPUS") == 0) return true;
        if (strcasecmp(codec, "FLAC") == 0) return true;
        if (strcasecmp(codec, "UNKNOWN") == 0) return true;
        return false;
    }

    static bool hasWordICase(const char* text, const char* word) {
        if (!text || !word || !*word) return false;
        size_t wlen = strlen(word);
        for (const char* p = text; *p; p++) {
            if (strncasecmp(p, word, wlen) == 0) {
                bool leftOk  = (p == text) || !isalnum((unsigned char)p[-1]);
                bool rightOk = !isalnum((unsigned char)p[wlen]);
                if (leftOk && rightOk) return true;
            }
        }
        return false;
    }

    static bool hasExactCsvTag(const char* tags, const char* target) {
        if (!tags || !*tags || !target || !*target) return false;
        size_t tlen = strlen(target);
        const char* p = tags;
        while (*p) {
            while (*p == ' ' || *p == ',') p++;
            const char* start = p;
            while (*p && *p != ',') p++;
            const char* end = p;
            while (end > start && end[-1] == ' ') end--;
            if ((size_t)(end - start) == tlen && strncasecmp(start, target, tlen) == 0) return true;
        }
        return false;
    }

    static bool isNonRadioOrThrottled(const char* name, const char* url, const char* tags) {
        if (url && isOfficialAirUrl(url)) return false;
        if (url && *url) {
            if (containsICase(url, "qingting.fm") || containsICase(url, "qtfm.cn")) return true;
            if (containsICase(url, "360p") || containsICase(url, "480p") || containsICase(url, "576p") ||
                containsICase(url, "720p") || containsICase(url, "1080p") ||
                containsICase(url, "tzwj_video") || containsICase(url, "video.m3u8") ||
                containsICase(url, "livetv") || containsICase(url, "/tv/") || containsICase(url, "/camera/") ||
                containsICase(url, "liveatc.net") || containsICase(url, "dropbox.com") ||
                containsICase(url, "myalicdn.com/audio/") || containsICase(url, "wstvcpudali.v.myalicdn.com") ||
                containsICase(url, "${Date.now")) return true;
        }
        if (name && *name) {
            if (hasWordICase(name, "tv") || hasWordICase(name, "cctv") || hasWordICase(name, "cetv") ||
                hasWordICase(name, "chtv") || hasWordICase(name, "btv") || hasWordICase(name, "iptv")) return true;
            if (strstr(name, "\xE5\x8D\xAB\xE8\xA7\x86") || strstr(name, "\xE8\xA1\x9B\xE8\xA6\x96") ||
                strstr(name, "\xE7\x94\xB5\xE8\xA7\x86") || strstr(name, "\xE9\x9B\xBB\xE8\xA6\x96") ||
                strstr(name, "\xE4\xBC\xB4\xE9\x9F\xB3") || strstr(name, "\xE6\xB5\x8B\xE8\xAF\x95") ||
                strstr(name, "\xE5\x81\x9C\xE6\x92\xAD")) return true;
        }
        if (tags && *tags) {
            if (hasExactCsvTag(tags, "tv") || hasExactCsvTag(tags, "television") ||
                hasExactCsvTag(tags, "iptv") || hasExactCsvTag(tags, "video") ||
                hasExactCsvTag(tags, "webcam") || hasExactCsvTag(tags, "atc")) return true;
        }
        return false;
    }

    void ensureDefaultConfig() {
        if (!SD_MMC.exists(kStationsDir)) {
            SD_MMC.mkdir(kStationsDir);
        }
        if (SD_MMC.exists(kConfigPath)) return;

        File f = SD_MMC.open(kConfigPath, "w", true);
        if (!f) return;
        f.println("# WebRadio OS - Radio Browser Worldwide Auto-Sync");
        f.println("# mode=all fetches ALL countries with >= min_stations working streams");
        f.println("# mode=custom fetches only the ISO2,FileName,MaxStations lines below");
        f.println("mode=all");
        f.println("interval_hours=24");
        f.println("min_stations=1");
        f.println("max_per_country=0");
        f.println("fetch_logos=true");
        f.println("# Your primary /Stations/AIR.json is always protected and pinned #1.");
        f.println("# Example custom entries (used only if mode=custom):");
        f.println("# IN,INDIA,0");
        f.println("# GB,UK,500");
        f.close();
        printfln(s_tag.sd_card, ANSI_ESC_GREEN "Created default {}", kConfigPath);
    }

    bool loadConfig(std::vector<CountryJob>& customJobs) {
        customJobs.clear();
        m_modeAll = true;
        m_fetchLogos = true;
        m_intervalHours = 24;
        m_minStations = 1;
        m_maxPerCountry = 0;
        ensureDefaultConfig();

        File f = SD_MMC.open(kConfigPath, "r");
        if (!f) return true;

        char line[128];
        while (f.available()) {
            size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1);
            line[n] = '\0';
            while (n > 0 && (line[n - 1] == '\r' || line[n - 1] == ' ' || line[n - 1] == '\t')) {
                line[--n] = '\0';
            }
            char* p = line;
            while (*p == ' ' || *p == '\t') p++;
            if (*p == '\0' || *p == '#') continue;

            if (strncasecmp(p, "mode=", 5) == 0) {
                m_modeAll = (strcasecmp(p + 5, "custom") != 0);
                continue;
            }
            if (strncasecmp(p, "interval_hours=", 15) == 0) {
                uint32_t h = (uint32_t)strtoul(p + 15, nullptr, 10);
                if (h >= 1 && h <= 720) m_intervalHours = h;
                continue;
            }
            if (strncasecmp(p, "min_stations=", 13) == 0) {
                uint32_t ms = (uint32_t)strtoul(p + 13, nullptr, 10);
                if (ms >= 1 && ms <= 500) m_minStations = (uint16_t)ms;
                continue;
            }
            if (strncasecmp(p, "max_per_country=", 16) == 0) {
                uint32_t mc = (uint32_t)strtoul(p + 16, nullptr, 10);
                if (mc == 0 || (mc >= 10 && mc <= 20000)) m_maxPerCountry = (uint16_t)mc; // 0 = all working stations
                continue;
            }
            if (strncasecmp(p, "fetch_logos=", 12) == 0) {
                m_fetchLogos = (strcasecmp(p + 12, "false") != 0 && strcmp(p + 12, "0") != 0);
                continue;
            }

            char* c1 = strchr(p, ',');
            if (!c1) continue;
            *c1 = '\0';
            char* c2 = strchr(c1 + 1, ',');
            if (!c2) continue;
            *c2 = '\0';

            if (strlen(p) == 2 && strlen(c1 + 1) > 0) {
                CountryJob job;
                snprintf(job.code, sizeof(job.code), "%c%c",
                         (char)toupper((unsigned char)p[0]),
                         (char)toupper((unsigned char)p[1]));
                snprintf(job.fileName, sizeof(job.fileName), "%s", c1 + 1);
                uint32_t lim = (uint32_t)strtoul(c2 + 1, nullptr, 10);
                job.maxStations = (lim == 0 || (lim >= 5 && lim <= 20000)) ? (uint16_t)lim : m_maxPerCountry;
                if (strcasecmp(job.fileName, "AIR") != 0) {
                    customJobs.push_back(job);
                }
            }
        }
        f.close();
        return m_modeAll || !customJobs.empty();
    }

    void loadSyncState() {
        if (!SD_MMC.exists(kStatePath)) return;
        File f = SD_MMC.open(kStatePath, "r");
        if (!f) return;
        char   buf[64] = {0};
        size_t n = f.readBytesUntil('\n', buf, sizeof(buf) - 1);
        buf[n] = '\0';
        f.close();
        long long     ep  = 0;
        unsigned long srv = 0, syn = 0;
        int got = sscanf(buf, "%lld,%lu,%lu", &ep, &srv, &syn);
        if (got >= 1) m_lastSyncEpoch.store((int64_t)ep);
        if (got >= 2) m_serverStations.store((uint32_t)srv);
        if (got >= 3) m_syncedStations.store((uint32_t)syn);
    }

    int64_t readLastSyncEpoch() {
        loadSyncState();
        return m_lastSyncEpoch.load();
    }

    void saveSyncState(int64_t epoch, uint32_t serverTotal, uint32_t syncedTotal) {
        if (epoch > 1700000000LL) m_lastSyncEpoch.store(epoch);
        if (serverTotal > 0)      m_serverStations.store(serverTotal);
        m_syncedStations.store(syncedTotal);
        m_infoDirty.store(true);
        File f = SD_MMC.open(kStatePath, "w", true);
        if (!f) return;
        f.printf("%lld,%lu,%lu\n",
                 (long long)m_lastSyncEpoch.load(),
                 (unsigned long)m_serverStations.load(),
                 (unsigned long)m_syncedStations.load());
        f.close();
    }

    bool fetchAllCountryJobs(std::vector<CountryJob>& jobs, char* objBuf, size_t objBufSize) {
        jobs.clear();
        std::vector<uint16_t> seenIso;
        uint32_t              serverSum = 0;

        for (size_t m = 0; m < 4; m++) {
            const char* host = kMirrors[m];
            NetworkClientSecure tls;
            tls.useBuiltinCACertBundle();
            tls.setHandshakeTimeout(12);
            tls.setTimeout(1000);

            bool connected = tls.connect(host, 443, 8000);
            if (!connected) continue;

            tls.printf("GET /json/countries?hidebroken=true HTTP/1.1\r\n"
                       "Host: %s\r\n"
                       "User-Agent: WebRadioOS/6.7\r\n"
                       "Accept: application/json\r\n"
                       "Accept-Encoding: identity\r\n"
                       "Connection: close\r\n\r\n",
                       host);

            BufferedReader reader(&tls);
            char           hdrLine[256];
            if (!reader.readHeaderLine(hdrLine, sizeof(hdrLine)) || strstr(hdrLine, " 200 ") == nullptr) {
                tls.stop();
                continue;
            }

            bool chunked = false;
            while (reader.readHeaderLine(hdrLine, sizeof(hdrLine))) {
                if (hdrLine[0] == '\0') break;
                if (containsICase(hdrLine, "transfer-encoding:") && containsICase(hdrLine, "chunked")) {
                    chunked = true;
                }
            }
            reader.isChunked = chunked;

            uint16_t parsed = 0;
            while (true) {
                int c = reader.nextByte();
                while (c >= 0 && c != '{') c = reader.nextByte();
                if (c < 0) break;

                size_t len = 0;
                int    depth = 1;
                bool   inStr = false;
                bool   esc = false;
                bool   overflow = false;
                objBuf[len++] = '{';

                while (depth > 0) {
                    c = reader.nextByte();
                    if (c < 0) break;
                    if (len + 1 < objBufSize) {
                        objBuf[len++] = (char)c;
                    } else {
                        overflow = true;
                    }
                    if (inStr) {
                        if (esc) esc = false;
                        else if (c == '\\') esc = true;
                        else if (c == '\"') inStr = false;
                    } else {
                        if (c == '\"') inStr = true;
                        else if (c == '{') depth++;
                        else if (c == '}') depth--;
                    }
                }
                if (depth != 0) break;
                parsed++;
                if ((parsed % 16) == 0) vTaskDelay(pdMS_TO_TICKS(1));
                if (overflow) continue;
                objBuf[len] = '\0';

                int32_t stCnt = extractJsonInt(objBuf, "stationcount", 0);
                if (stCnt < (int32_t)m_minStations) continue;

                char iso[8];
                if (!extractJsonString(objBuf, "iso_3166_1", iso, sizeof(iso), false)) continue;
                if (strlen(iso) != 2 || !isupper((unsigned char)iso[0]) || !isupper((unsigned char)iso[1])) continue;

                uint16_t key = ((uint16_t)(unsigned char)iso[0] << 8) | (uint16_t)(unsigned char)iso[1];
                bool     dup = false;
                for (uint16_t k : seenIso) {
                    if (k == key) {
                        dup = true;
                        break;
                    }
                }
                if (dup) continue;
                if (stCnt > 0) serverSum += (uint32_t)stCnt;

                char rawName[64]; 
                if (!extractJsonString(objBuf, "name", rawName, sizeof(rawName), false)) continue;

                CountryJob job; // Prevent Duplicate Filenames Across All ~200+ Countries
                snprintf(job.code, sizeof(job.code), "%s", iso);
                sanitizeCountryFileName(iso, rawName, job.fileName, sizeof(job.fileName));
                for (const auto& existing : jobs) {
                    if (strcasecmp(existing.fileName, job.fileName) == 0) {
                        size_t fl = strlen(job.fileName);
                        if (fl + 4 < sizeof(job.fileName)) {
                            snprintf(job.fileName + fl, sizeof(job.fileName) - fl, "_%s", iso);
                        }
                        break;
                    }
                }
                // Always uncap India (IN); other countries follow m_maxPerCountry (0 = uncapped)
                job.maxStations = (strcasecmp(iso, "IN") == 0) ? 0 : m_maxPerCountry;
                seenIso.push_back(key);
                jobs.push_back(job);
            }

            tls.stop();
            if (!jobs.empty()) {
                // Put India first, then sort remaining countries A-Z
                std::sort(jobs.begin(), jobs.end(), [](const CountryJob& a, const CountryJob& b) {
                    bool aIn = (strcasecmp(a.code, "IN") == 0);
                    bool bIn = (strcasecmp(b.code, "IN") == 0);
                    if (aIn != bIn) return aIn;
                    return strcasecmp(a.fileName, b.fileName) < 0;
                });
                m_serverStations.store(serverSum);
                m_infoDirty.store(true);
                printfln(s_tag.action, ANSI_ESC_GREEN "RadioBrowser: discovered {} countries ({} server stations) via {}",
                         jobs.size(), serverSum, host);
                return true;
            }
        }
        return false;
    }

    bool fetchEndpointToFile(const char* apiEndpoint, const char* defaultCc, uint16_t targetMax,
                             File& out, std::unordered_set<uint32_t>& seenUrls, uint16_t& saved,
                             bool& firstEntry, char* objBuf, size_t objBufSize, const char*& usedHost,
                             bool excludeAir = false, std::vector<AirCandidate>* collectedAir = nullptr) {
        constexpr uint16_t kPageSize = 250;
        const uint16_t     limitCap  = (targetMax == 0) ? 60000 : targetMax;
        static size_t      s_mirrorIdx = 0;

        bool     allComplete = true;
        uint32_t offset = 0;
        while (saved < limitCap && offset < 25000 && !s_f_otaRunning) {
            while ((s_f_recording || recorder.running) && !s_f_otaRunning) vTaskDelay(pdMS_TO_TICKS(250));
            if (s_f_otaRunning) break;
            uint32_t lowBufWait = 0;
            while (s_f_audioLowBuf && !s_f_otaRunning && lowBufWait < 60) {
                vTaskDelay(pdMS_TO_TICKS(250));
                lowBufWait++;
            }
            if (s_f_otaRunning) break;
            uint16_t rem       = limitCap - saved;
            uint16_t pageLimit = (targetMax == 0) ? kPageSize : std::min<uint16_t>(std::max<uint16_t>(rem * 2, 100), kPageSize);
            char     reqPath[224];
            snprintf(reqPath, sizeof(reqPath),
                     "%s?hidebroken=true&order=votes&reverse=true&limit=%u&offset=%lu",
                     apiEndpoint, pageLimit, (unsigned long)offset);

            bool     pageDone = false;
            uint16_t parsedObjs = 0;

            for (int attempt = 0; attempt < 2 && !pageDone && !s_f_otaRunning; attempt++) {
                if (attempt > 0) vTaskDelay(pdMS_TO_TICKS(1500));

                for (size_t m = 0; m < 4 && !s_f_otaRunning; m++) {
                    size_t      mi   = (s_mirrorIdx + m) % 4;
                    const char* host = kMirrors[mi];
                    NetworkClientSecure tls;
                    tls.useBuiltinCACertBundle();
                    tls.setHandshakeTimeout(12);
                    tls.setTimeout(1000);

                    bool connected = tls.connect(host, 443, 8000);
                    if (!connected) {
                        vTaskDelay(pdMS_TO_TICKS(150));
                        continue;
                    }

                    tls.printf("GET %s HTTP/1.1\r\n"
                               "Host: %s\r\n"
                               "User-Agent: WebRadioOS/6.7\r\n"
                               "Accept: application/json\r\n"
                               "Accept-Encoding: identity\r\n"
                               "Connection: close\r\n\r\n",
                               reqPath, host);

                    BufferedReader reader(&tls);
                    reader.idleTimeoutMs = 15000;
                    char hdrLine[256];
                    if (!reader.readHeaderLine(hdrLine, sizeof(hdrLine)) || strstr(hdrLine, " 200 ") == nullptr) {
                        tls.stop();
                        vTaskDelay(pdMS_TO_TICKS(300));
                        continue;
                    }

                    bool chunked = false;
                    while (reader.readHeaderLine(hdrLine, sizeof(hdrLine))) {
                        if (hdrLine[0] == '\0') break;
                        if (containsICase(hdrLine, "transfer-encoding:") && containsICase(hdrLine, "chunked")) {
                            chunked = true;
                        }
                    }
                    reader.isChunked = chunked;

                    uint16_t attemptParsed = 0;
                    bool     sawArrayEnd = false;
                    bool     streamTruncated = false;

                    while (saved < limitCap) {
                        int c = reader.nextByte();
                        while (c >= 0 && c != '{' && c != ']') c = reader.nextByte();
                        if (c == ']') {
                            sawArrayEnd = true;
                            break;
                        }
                        if (c < 0) {
                            streamTruncated = true;
                            break;
                        }

                        size_t len = 0;
                        int    depth = 1;
                        bool   inStr = false;
                        bool   esc = false;
                        bool   overflow = false;
                        objBuf[len++] = '{';

                        while (depth > 0) {
                            c = reader.nextByte();
                            if (c < 0) break;
                            if (len + 1 < objBufSize) {
                                objBuf[len++] = (char)c;
                            } else {
                                overflow = true;
                            }
                            if (inStr) {
                                if (esc) esc = false;
                                else if (c == '\\') esc = true;
                                else if (c == '\"') inStr = false;
                            } else {
                                if (c == '\"') inStr = true;
                                else if (c == '{') depth++;
                                else if (c == '}') depth--;
                            }
                        }

                        if (depth != 0) {
                            streamTruncated = true;
                            break;
                        }
                        attemptParsed++;
                        if ((attemptParsed % 4) == 0) vTaskDelay(pdMS_TO_TICKS(1));
                        if (overflow) continue;
                        objBuf[len] = '\0';

                        int32_t okCheck = extractJsonInt(objBuf, "lastcheckok", 0);
                        int32_t sslErr  = extractJsonInt(objBuf, "ssl_error", 0);
                        if (okCheck != 1 || sslErr != 0) continue;

                        char codec[24];
                        extractJsonString(objBuf, "codec", codec, sizeof(codec), false);
                        if (!isSupportedCodec(codec)) continue;

                        int32_t br = extractJsonInt(objBuf, "bitrate", 0);
                        if (br > 512 && strcasecmp(codec, "FLAC") != 0) continue; // Skip HD video bitrates

                        char url[320];
                        if (!extractJsonString(objBuf, "url_resolved", url, sizeof(url), true)) {
                            if (!extractJsonString(objBuf, "url", url, sizeof(url), true)) continue;
                        }
                        if (strncasecmp(url, "http://", 7) != 0 && strncasecmp(url, "https://", 8) != 0) continue;
                        if (containsICase(url, "/v=pv") || containsICase(url, "channel_hd") || containsICase(url, "/b=5070016")) continue;

                        uint32_t h = fnv1aHash(url); if (seenUrls.count(h)) continue;

                        char name[68];
                        if (!extractJsonString(objBuf, "name", name, sizeof(name), false)) continue;
                        if (excludeAir && isDedicatedAirStation(name, url)) {
                            if (collectedAir && isOfficialAirUrl(url) && hasCleanAirName(name)) {
                                AirCandidate ac;
                                snprintf(ac.name, sizeof(ac.name), "%s", name);
                                snprintf(ac.url, sizeof(ac.url), "%s", url);
                                collectedAir->push_back(ac);
                            }
                            continue;
                        }
                        char tags[96];
                        tags[0] = '\0';
                        extractJsonString(objBuf, "tags", tags, sizeof(tags), false);
                        if (isNonRadioOrThrottled(name, url, tags)) continue;

                        char cc[8];
                        if (!extractJsonString(objBuf, "countrycode", cc, sizeof(cc), false) || strlen(cc) != 2) {
                            snprintf(cc, sizeof(cc), "%s", defaultCc);
                        } else {
                            cc[0] = (char)toupper((unsigned char)cc[0]);
                            cc[1] = (char)toupper((unsigned char)cc[1]);
                        }

                        if (!firstEntry) out.print(",\n");
                        out.printf("  [\"*\", \"%s\", \"%s\", \"%s\"]", cc, name, url);
                        firstEntry = false;
                        seenUrls.insert(h);
                        saved++;
                    }

                    tls.stop();
                    if (!streamTruncated && (sawArrayEnd || saved >= limitCap)) {
                        parsedObjs = attemptParsed;
                        pageDone = true;
                        usedHost = host;
                        s_mirrorIdx = mi;
                        break;
                    }
                    vTaskDelay(pdMS_TO_TICKS(300));
                }
            }

            if (!pageDone) {
                allComplete = false;
                break;
            }
            if (parsedObjs < pageLimit) break;
            offset += pageLimit;
            vTaskDelay(pdMS_TO_TICKS(150));
        }
        if (s_f_otaRunning) allComplete = false;
        return allComplete;
    }

    int syncOneCountry(const CountryJob& job, char* objBuf, size_t objBufSize) {
        char tmpPath[96], finalPath[96], endpoint[96];
        snprintf(tmpPath, sizeof(tmpPath), "%s/%s.tmp", kStationsDir, job.fileName);
        snprintf(finalPath, sizeof(finalPath), "%s/%s.json", kStationsDir, job.fileName);
        snprintf(endpoint, sizeof(endpoint), "/json/stations/bycountrycodeexact/%s", job.code);
        File out = SD_MMC.open(tmpPath, "w", true);
        if (!out) return -1;
        out.print("[\n");
        std::unordered_set<uint32_t> seenUrls;
        seenUrls.reserve(512);
        uint16_t    saved = 0;
        bool        firstEntry = true;
        const char* usedHost = kMirrors[0];
        bool        isIndia = (strcasecmp(job.fileName, "INDIA") == 0);
        std::vector<AirCandidate> extraAir;
        bool complete = fetchEndpointToFile(endpoint, job.code, job.maxStations, out, seenUrls, saved, firstEntry,
                                            objBuf, objBufSize, usedHost, isIndia, isIndia ? &extraAir : nullptr);
        out.print("\n]\n");
        out.close();
        if (isIndia && !extraAir.empty()) {
            int added = mergeAirCandidatesIntoAirJson(extraAir);
            if (added > 0) {
                printfln(s_tag.sd_card, ANSI_ESC_GREEN "RadioBrowser: moved {} unique Akashvani stations -> /Stations/AIR.json", added);
            }
        }
        bool hadExisting = SD_MMC.exists(finalPath);
        if (!complete && hadExisting) {
            SD_MMC.remove(tmpPath);
            printfln(s_tag.sd_card, ANSI_ESC_YELLOW "RadioBrowser: incomplete fetch for {} ({} partial) - kept existing SD file",
                     job.fileName, saved);
            return 0;
        }
        if (saved > 0) {
            if (hadExisting) SD_MMC.remove(finalPath);
            SD_MMC.rename(tmpPath, finalPath);
            printfln(s_tag.sd_card, ANSI_ESC_GREEN "RadioBrowser: saved {} stations -> {} ({})", saved, finalPath, usedHost);
            return (int)saved;
        }
        SD_MMC.remove(tmpPath);
        return 0;
    }
    int mergeJsonFilesIntoIndia(const std::vector<String>& srcPaths) {
        if (srcPaths.empty()) return 0;
        const char* dstPath = "/Stations/INDIA.json";
        const char* tmpPath = "/Stations/INDIA.merge.tmp";

        auto normUrlHash = [](const char* u) -> uint32_t {
            String s(u ? u : "");
            s.trim();
            s.toLowerCase();
            return fnv1aHash(s.c_str());
        };

        auto parseFile = [](const char* path) -> cJSON* {
            if (!SD_MMC.exists(path)) return nullptr;
            File rf = SD_MMC.open(path, "r");
            if (!rf) return nullptr;
            size_t sz = rf.size();
            if (sz < 4 || sz > 4UL * 1024UL * 1024UL) { rf.close(); return nullptr; }
            char* buf = static_cast<char*>(ps_malloc(sz + 1));
            if (!buf) buf = static_cast<char*>(malloc(sz + 1));
            if (!buf) { rf.close(); return nullptr; }
            size_t rd = rf.readBytes(buf, sz);
            rf.close();
            buf[rd] = 0;
            cJSON* root = cJSON_Parse(buf);
            free(buf);
            if (!root || !cJSON_IsArray(root)) {
                if (root) cJSON_Delete(root);
                return nullptr;
            }
            return root;
        };

        File wf = SD_MMC.open(tmpPath, "w", true);
        if (!wf) return 0;
        wf.print("[\n");

        std::unordered_set<uint32_t> seenUrls;
        seenUrls.reserve(1024);
        int written = 0;
        int added   = 0;

        auto appendRows = [&](cJSON* arr, bool countAsAdded) {
            if (!arr) return;
            cJSON* row = nullptr;
            cJSON_ArrayForEach(row, arr) {
                if (!cJSON_IsArray(row) || cJSON_GetArraySize(row) < 4) continue;
                cJSON* jf = cJSON_GetArrayItem(row, 0);
                cJSON* jc = cJSON_GetArrayItem(row, 1);
                cJSON* jn = cJSON_GetArrayItem(row, 2);
                cJSON* ju = cJSON_GetArrayItem(row, 3);
                if (!cJSON_IsString(jn) || !cJSON_IsString(ju)) continue;
                const char* fav  = (cJSON_IsString(jf) && jf->valuestring) ? jf->valuestring : "*";
                const char* cc   = (cJSON_IsString(jc) && jc->valuestring && jc->valuestring[0]) ? jc->valuestring : "IN";
                const char* name = jn->valuestring;
                const char* url  = ju->valuestring;
                if (!name[0] || strlen(url) < 8) continue;
                if (isDedicatedAirStation(name, url)) continue;
                uint32_t uh = normUrlHash(url);
                if (!seenUrls.insert(uh).second) continue;
                if (written > 0) wf.print(",\n");
                wf.print("  ["); writeJsonEscaped(wf, fav);
                wf.print(", ");  writeJsonEscaped(wf, cc);
                wf.print(", ");  writeJsonEscaped(wf, name);
                wf.print(", ");  writeJsonEscaped(wf, url);
                wf.print("]");
                written++;
                if (countAsAdded) added++;
            }
        };

        cJSON* baseRoot = parseFile(dstPath);
        appendRows(baseRoot, false);
        if (baseRoot) cJSON_Delete(baseRoot);

        for (const auto& sp : srcPaths) {
            cJSON* srcRoot = parseFile(sp.c_str());
            appendRows(srcRoot, true);
            if (srcRoot) cJSON_Delete(srcRoot);
            vTaskDelay(1);
        }

        wf.print("\n]\n");
        wf.flush();
        wf.close();

        if (written > 0) {
            if (SD_MMC.exists(dstPath)) SD_MMC.remove(dstPath);
            if (!SD_MMC.rename(tmpPath, dstPath)) {
                SD_MMC.remove(tmpPath);
                return 0;
            }
        } else {
            SD_MMC.remove(tmpPath);
        }

        for (const auto& sp : srcPaths) {
            if (SD_MMC.exists(sp.c_str())) SD_MMC.remove(sp.c_str());
        }
        return added;
    }

    void consolidateIndiaRegionalFiles(bool allowRescan = false) {
        if (!SD_MMC.exists(kStationsDir)) return;
        File dir = SD_MMC.open(kStationsDir);
        if (!dir || !dir.isDirectory()) { if (dir) dir.close(); return; }
        std::vector<String> regFiles;
        while (true) {
            File entry = dir.openNextFile();
            if (!entry) break;
            if (!entry.isDirectory()) {
                String nm(entry.name());
                int sl = nm.lastIndexOf("/");
                if (sl >= 0) nm = nm.substring(sl + 1);
                String low = nm;
                low.toLowerCase();
                if (low.startsWith("india_") && low.endsWith(".json")) {
                    regFiles.push_back(String(kStationsDir) + "/" + nm);
                }
            }
            entry.close();
        }
        dir.close();
        if (regFiles.empty()) return;
        int added = mergeJsonFilesIntoIndia(regFiles);
        printfln(s_tag.sd_card, ANSI_ESC_GREEN "RadioBrowser: merged {} regional files (+{} unique stations) into /Stations/INDIA.json",
                 (unsigned)regFiles.size(), added);
        if (allowRescan && staMgnt.getGroupCount() > 0) staMgnt.scanStationGroups();
    }

    void syncIndianLanguages(char* objBuf, size_t objBufSize, uint32_t& totalStations, uint16_t& okLists) {
        (void)okLists;
        static constexpr LangTerm kHindi[]     = {{"hindi", false}};
        static constexpr LangTerm kTelugu[]    = {{"telugu", false}};
        static constexpr LangTerm kTamil[]     = {{"tamil", false}};
        static constexpr LangTerm kKannada[]   = {{"kannada", false}};
        static constexpr LangTerm kMalayalam[] = {{"malayalam", false}};
        static constexpr LangTerm kMarathi[]   = {{"marathi", false}};
        static constexpr LangTerm kSanskrit[]  = {{"sanskrit", false}};
        static constexpr LangTerm kPunjabi[]   = {{"punjabi", false}, {"panjabi", false}};
        static constexpr LangTerm kBengali[]   = {{"bengali", false}, {"bangla", false}};
        static constexpr LangTerm kGujarati[]  = {{"gujarati", false}};
        static constexpr LangTerm kOdia[]      = {{"odia", true}, {"oriya", false}};
        static constexpr LangTerm kUrdu[]      = {{"urdu", false}};
        static constexpr LangTerm kRegional[]  = {
            {"assamese", false}, {"bhojpuri", false}, {"kashmiri", false}, {"konkani", false},
            {"manipuri", false}, {"meitei", false},   {"nepali", false},   {"sindhi", false},
            {"rajasthani", false}, {"haryanvi", false}, {"maithili", false}, {"dogri", false},
            {"santali", false},  {"bodo", true},      {"tulu", false},     {"marwari", false},
            {"chhattisgarhi", false}, {"garhwali", false}, {"kumaoni", false}, {"mizo", false},
            {"khasi", false}
        };

        static constexpr LangGroup kGroups[] = {
            {"INDIA_HINDI",     "Hindi",     kHindi,     sizeof(kHindi) / sizeof(kHindi[0])},
            {"INDIA_TELUGU",    "Telugu",    kTelugu,    sizeof(kTelugu) / sizeof(kTelugu[0])},
            {"INDIA_TAMIL",     "Tamil",     kTamil,     sizeof(kTamil) / sizeof(kTamil[0])},
            {"INDIA_KANNADA",   "Kannada",   kKannada,   sizeof(kKannada) / sizeof(kKannada[0])},
            {"INDIA_MALAYALAM", "Malayalam", kMalayalam, sizeof(kMalayalam) / sizeof(kMalayalam[0])},
            {"INDIA_MARATHI",   "Marathi",   kMarathi,   sizeof(kMarathi) / sizeof(kMarathi[0])},
            {"INDIA_SANSKRIT",  "Sanskrit",  kSanskrit,  sizeof(kSanskrit) / sizeof(kSanskrit[0])},
            {"INDIA_PUNJABI",   "Punjabi",   kPunjabi,   sizeof(kPunjabi) / sizeof(kPunjabi[0])},
            {"INDIA_BENGALI",   "Bengali",   kBengali,   sizeof(kBengali) / sizeof(kBengali[0])},
            {"INDIA_GUJARATI",  "Gujarati",  kGujarati,  sizeof(kGujarati) / sizeof(kGujarati[0])},
            {"INDIA_ODIA",      "Odia",      kOdia,      sizeof(kOdia) / sizeof(kOdia[0])},
            {"INDIA_URDU",      "Urdu",      kUrdu,      sizeof(kUrdu) / sizeof(kUrdu[0])},
            {"INDIA_REGIONAL",  "Regional",  kRegional,  sizeof(kRegional) / sizeof(kRegional[0])}
        };

        const char* langTmp = "/Stations/INDIA_LANG.tmp";
        File out = SD_MMC.open(langTmp, "w", true);
        if (!out) return;
        out.print("[\n");
        std::unordered_set<uint32_t> seenUrls;
        seenUrls.reserve(512);
        uint16_t    saved      = 0;
        bool        firstEntry = true;
        const char* usedHost   = kMirrors[0];

        constexpr size_t kNumGroups = sizeof(kGroups) / sizeof(kGroups[0]);
        for (size_t g = 0; g < kNumGroups && !s_f_otaRunning; g++) {
            setStatus("Syncing India %s (%u/%u)...", kGroups[g].label, (unsigned)(g + 1), (unsigned)kNumGroups);
            for (size_t t = 0; t < kGroups[g].termCount && !s_f_otaRunning; t++) {
                char endpoint[96];
                snprintf(endpoint, sizeof(endpoint),
                         kGroups[g].terms[t].exact ? "/json/stations/bylanguageexact/%s" : "/json/stations/bylanguage/%s",
                         kGroups[g].terms[t].term);
                fetchEndpointToFile(endpoint, "IN", 0, out, seenUrls, saved, firstEntry, objBuf, objBufSize, usedHost, true, nullptr);
                vTaskDelay(pdMS_TO_TICKS(40));
            }
            vTaskDelay(pdMS_TO_TICKS(60));
        }
        out.print("\n]\n");
        out.close();

        if (saved > 0) {
            std::vector<String> src;
            src.push_back(String(langTmp));
            int added = mergeJsonFilesIntoIndia(src);
            if (added > 0) {
                totalStations += (uint32_t)added;
                printfln(s_tag.sd_card, ANSI_ESC_GREEN "RadioBrowser: merged {} Indian regional stations -> /Stations/INDIA.json ({})", added, usedHost);
            }
        } else {
            SD_MMC.remove(langTmp);
        }
        consolidateIndiaRegionalFiles();
    }
    // ---- On-Demand Station Logo Fetcher (validates <=192x192 baseline JPG or PNG) ----
    static bool checkSupportedLogoImage(const uint8_t* data, size_t len, const char*& outExt) {
        if (!data || len < 32) return false;
        // PNG: 89 50 4E 47 0D 0A 1A 0A, IHDR width@16..19, height@20..23
        if (data[0] == 0x89 && data[1] == 'P' && data[2] == 'N' && data[3] == 'G') {
            uint32_t w = ((uint32_t)data[16] << 24) | ((uint32_t)data[17] << 16) | ((uint32_t)data[18] << 8) | data[19];
            uint32_t h = ((uint32_t)data[20] << 24) | ((uint32_t)data[21] << 16) | ((uint32_t)data[22] << 8) | data[23];
            if (w >= 16 && h >= 16 && w <= 144 && h <= 144) {
                outExt = ".png";
                return true;
            }
            return false;
        }
        // Baseline JPEG: FF D8 FF ... FF C0 (SOF0 required by getImageSize)
        if (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF) {
            size_t i = 2;
            while (i + 9 < len) {
                if (data[i] != 0xFF) {
                    i++;
                    continue;
                }
                while (i < len && data[i] == 0xFF) i++;
                if (i >= len) break;
                uint8_t marker = data[i++];
                if (marker == 0xD8 || marker == 0xD9 || marker == 0x00 || (marker >= 0xD0 && marker <= 0xD7)) continue;
                if (i + 2 > len) break;
                uint16_t segLen = ((uint16_t)data[i] << 8) | data[i + 1];
                if (marker == 0xC0 && i + 7 < len) {
                    uint16_t h = ((uint16_t)data[i + 3] << 8) | data[i + 4];
                    uint16_t w = ((uint16_t)data[i + 5] << 8) | data[i + 6];
                    if (w >= 16 && h >= 16 && w <= 192 && h <= 192) {
                        outExt = ".jpg";
                        return true;
                    }
                    return false;
                }
                if (segLen < 2) break;
                i += segLen;
            }
        }
        return false;
    }

    bool lookupFaviconUrl(const char* stationName,
                          const char* streamUrl, char* favOut,
                          size_t favMax, char* objBuf,
                          size_t objBufSize) {
        favOut[0] = '\0';
        struct LookupWork {
            char encParam[480];
            char reqPath[540];
            char hdr[256];
        };
        auto* wk = static_cast<LookupWork*>(
            ps_malloc(sizeof(LookupWork)));
        if (!wk) wk = static_cast<LookupWork*>(
            malloc(sizeof(LookupWork)));
        if (!wk) return false;
        struct WkGuard { LookupWork* p; ~WkGuard() { free(p); } };
        WkGuard wg{wk};

        for (int pass = 0; pass < 2; pass++) {
            if (pass == 0) {
                if (!streamUrl ||
                    strncasecmp(streamUrl, "http", 4) != 0) continue;
                urlEncode(streamUrl, wk->encParam,
                          sizeof(wk->encParam));
                snprintf(wk->reqPath, sizeof(wk->reqPath),
                         "/json/stations/byurl?url=%s",
                         wk->encParam);
            } else {
                if (!stationName || stationName[0] == '\0') continue;
                urlEncode(stationName, wk->encParam,
                          sizeof(wk->encParam));
                snprintf(wk->reqPath, sizeof(wk->reqPath),
                         "/json/stations/bynameexact/%s?limit=1",
                         wk->encParam);
            }

            for (size_t m = 0; m < 2; m++) {
                NetworkClientSecure tls;
                tls.useBuiltinCACertBundle();
                tls.setHandshakeTimeout(12);
                tls.setTimeout(1500);
                if (!tls.connect(kMirrors[m], 443)) continue;

                tls.printf(
                    "GET %s HTTP/1.1\r\nHost: %s\r\n"
                    "User-Agent: WebRadioOS/6.7\r\n"
                    "Accept: application/json\r\n"
                    "Accept-Encoding: identity\r\n"
                    "Connection: close\r\n\r\n",
                    wk->reqPath, kMirrors[m]);

                auto* reader = new (std::nothrow) BufferedReader(&tls);
                if (!reader) { tls.stop(); continue; }
                struct RdGuard { BufferedReader* p; ~RdGuard() { delete p; } };
                RdGuard rg{reader};

                if (!reader->readHeaderLine(wk->hdr, sizeof(wk->hdr)) ||
                    strstr(wk->hdr, " 200 ") == nullptr) {
                    tls.stop();
                    continue;
                }
                bool chunked = false;
                while (reader->readHeaderLine(wk->hdr, sizeof(wk->hdr))) {
                    if (wk->hdr[0] == '\0') break;
                    if (containsICase(wk->hdr, "transfer-encoding:") &&
                        containsICase(wk->hdr, "chunked")) {
                        chunked = true;
                    }
                }
                reader->isChunked = chunked;

                int c = reader->nextByte();
                while (c >= 0 && c != '{') c = reader->nextByte();
                if (c == '{') {
                    size_t len = 0;
                    int    depth = 1;
                    bool   inStr = false, esc = false;
                    objBuf[len++] = '{';
                    while (depth > 0) {
                        c = reader->nextByte();
                        if (c < 0) break;
                        if (len + 1 < objBufSize) objBuf[len++] = (char)c;
                        if (inStr) {
                            if (esc) esc = false;
                            else if (c == '\\') esc = true;
                            else if (c == '\"') inStr = false;
                        } else {
                            if (c == '\"') inStr = true;
                            else if (c == '{') depth++;
                            else if (c == '}') depth--;
                        }
                    }
                    objBuf[len] = '\0';
                    tls.stop();
                    if (extractJsonString(objBuf, "favicon", favOut,
                                          favMax, true) &&
                        (strncasecmp(favOut, "http://", 7) == 0 ||
                         strncasecmp(favOut, "https://", 8) == 0)) {
                        return true;
                    }
                } else {
                    tls.stop();
                }
                break;
            }
        }
        return false;
    }

    bool downloadAndSaveLogo(const char* stationName,
                             const char* favUrl) {
        constexpr size_t kMaxLogoBytes = 131072;
        struct DlWork {
            char currentUrl[768];
            char hostPort[128];
            char path[640];
            char host[128];
            char hdr[256];
            char location[320];
            char outPath[160];
            char dirPath[32];
        };
        uint8_t* imgBuf = static_cast<uint8_t*>(
            ps_malloc(kMaxLogoBytes));
        auto* wk = static_cast<DlWork*>(ps_malloc(sizeof(DlWork)));
        if (!wk) wk = static_cast<DlWork*>(malloc(sizeof(DlWork)));
        if (!imgBuf || !wk) {
            if (imgBuf) free(imgBuf);
            if (wk) free(wk);
            return false;
        }
        struct MemGuard {
            uint8_t* a; DlWork* b;
            ~MemGuard() { free(a); free(b); }
        };
        MemGuard mg{imgBuf, wk};

        snprintf(wk->currentUrl, sizeof(wk->currentUrl), "%s", favUrl);
        bool savedOk = false;

        for (int hop = 0; hop < 3; hop++) {
            bool isHttps = (strncasecmp(wk->currentUrl, "https://", 8) == 0);
            bool isHttp  = (strncasecmp(wk->currentUrl, "http://", 7) == 0);
            if (!isHttps && !isHttp) break;

            const char* hostStart = wk->currentUrl + (isHttps ? 8 : 7);
            const char* slash = strchr(hostStart, '/');
            wk->hostPort[0] = '\0';
            snprintf(wk->path, sizeof(wk->path), "/");
            if (slash) {
                size_t hl = std::min<size_t>(
                    (size_t)(slash - hostStart),
                    sizeof(wk->hostPort) - 1);
                memcpy(wk->hostPort, hostStart, hl);
                wk->hostPort[hl] = '\0';
                snprintf(wk->path, sizeof(wk->path), "%s", slash);
            } else {
                snprintf(wk->hostPort, sizeof(wk->hostPort),
                         "%s", hostStart);
            }

            uint16_t port = isHttps ? 443 : 80;
            snprintf(wk->host, sizeof(wk->host), "%s", wk->hostPort);
            char* colon = strchr(wk->host, ':');
            if (colon) {
                *colon = '\0';
                port = (uint16_t)strtoul(colon + 1, nullptr, 10);
            }

            NetworkClient*      cli = nullptr;
            NetworkClient*      plain = nullptr;
            NetworkClientSecure* tls  = nullptr;
            if (isHttps) {
                tls = new (std::nothrow) NetworkClientSecure();
                if (!tls) break;
                tls->setInsecure();
                tls->setHandshakeTimeout(12);
                cli = tls;
            } else {
                plain = new (std::nothrow) NetworkClient();
                if (!plain) break;
                cli = plain;
            }
            struct CliGuard {
                NetworkClient* p; NetworkClientSecure* t;
                ~CliGuard() { delete p; delete t; }
            };
            CliGuard cg{plain, tls};

            cli->setTimeout(1500);
            if (!cli->connect(wk->host, port)) break;

            cli->printf(
                "GET %s HTTP/1.1\r\nHost: %s\r\n"
                "User-Agent: WebRadioOS/6.7\r\n"
                "Accept: image/png,image/jpeg,*/*\r\n"
                "Connection: close\r\n\r\n",
                wk->path, wk->host);

            auto* reader = new (std::nothrow) BufferedReader(cli);
            if (!reader) { cli->stop(); break; }
            struct RdGuard { BufferedReader* p; ~RdGuard() { delete p; } };
            RdGuard rg{reader};
            reader->idleTimeoutMs = 4500;

            if (!reader->readHeaderLine(wk->hdr, sizeof(wk->hdr))) {
                cli->stop();
                break;
            }
            int   statusCode = 0;
            char* sp = strchr(wk->hdr, ' ');
            if (sp) statusCode = atoi(sp + 1);

            wk->location[0] = '\0';
            int32_t contentLen = -1;
            bool    chunked = false;
            while (reader->readHeaderLine(wk->hdr, sizeof(wk->hdr))) {
                if (wk->hdr[0] == '\0') break;
                if (strncasecmp(wk->hdr, "Location:", 9) == 0) {
                    const char* loc = wk->hdr + 9;
                    while (*loc == ' ') loc++;
                    snprintf(wk->location, sizeof(wk->location),
                             "%s", loc);
                } else if (strncasecmp(wk->hdr,
                                       "Content-Length:", 15) == 0) {
                    contentLen = atoi(wk->hdr + 15);
                } else if (containsICase(wk->hdr,
                                         "transfer-encoding:") &&
                           containsICase(wk->hdr, "chunked")) {
                    chunked = true;
                }
            }

            if ((statusCode == 301 || statusCode == 302 ||
                 statusCode == 307 || statusCode == 308) &&
                wk->location[0] != '\0') {
                cli->stop();
                if (wk->location[0] == '/') {
                    snprintf(wk->currentUrl, sizeof(wk->currentUrl),
                             "%s://%s%s",
                             isHttps ? "https" : "http",
                             wk->hostPort, wk->location);
                } else {
                    snprintf(wk->currentUrl, sizeof(wk->currentUrl),
                             "%s", wk->location);
                }
                continue;
            }

            if (statusCode != 200 ||
                (contentLen > (int32_t)kMaxLogoBytes)) {
                cli->stop();
                break;
            }

            reader->isChunked = chunked;
            size_t got = 0;
            bool   tooBig = false;
            while (true) {
                int b = reader->nextByte();
                if (b < 0) break;
                if (got >= kMaxLogoBytes) {
                    tooBig = true;
                    break;
                }
                imgBuf[got++] = (uint8_t)b;
            }
            cli->stop();

            const char* ext = nullptr;
            if (!tooBig &&
                (contentLen <= 0 || (int32_t)got >= contentLen) &&
                checkSupportedLogoImage(imgBuf, got, ext)) {
                snprintf(wk->dirPath, sizeof(wk->dirPath),
                         "/logo/%s", displayConfig.tftSize);
                if (!SD_MMC.exists("/logo")) SD_MMC.mkdir("/logo");
                if (!SD_MMC.exists(wk->dirPath)) {
                    SD_MMC.mkdir(wk->dirPath);
                }
                snprintf(wk->outPath, sizeof(wk->outPath),
                         "%s/%s%s", wk->dirPath, stationName, ext);
                File f = SD_MMC.open(wk->outPath, "w", true);
                if (f) {
                    f.write(imgBuf, got);
                    f.close();
                    printfln(s_tag.sd_card,
                             ANSI_ESC_GREEN "Logo fetched -> {} ({} bytes)",
                             wk->outPath, got);
                    savedOk = true;
                }
            }
            break;
        }
        return savedOk;
    }

    static void logoTaskTrampoline(void* arg) {
        static_cast<RadioBrowserSync*>(arg)->runLogoWorker();
        vTaskDelete(nullptr);
    }

    void runLogoWorker() {
        char* objBuf = (char*)ps_malloc(4096);
        if (!objBuf) objBuf = (char*)malloc(4096);
        if (objBuf) {
            char favUrl[320];
            if (lookupFaviconUrl(m_logoJob.stationName, m_logoJob.streamUrl, favUrl, sizeof(favUrl), objBuf, 4096)) {
                char* encFav     = objBuf;
                char* resizedUrl = (char*)ps_malloc(1024);
                bool  ok         = false;
                if (resizedUrl) {
                    urlEncode(favUrl, encFav, 960);
                    snprintf(resizedUrl, 1024, "https://wsrv.nl/?url=%s&w=144&h=144&fit=cover&bg=000000&output=jpg&q=95", encFav);
                    ok = downloadAndSaveLogo(m_logoJob.stationName, resizedUrl);
                    free(resizedUrl);
                }
                if (!ok) {
                    // Fallback to direct favicon URL (modern_ui.hpp still crops/enlarges to 144x144)
                    ok = downloadAndSaveLogo(m_logoJob.stationName, favUrl);
                }
                if (ok) {
                    m_logoReadyFlag.store(true);
                }
            }
            free(objBuf);
        }
        m_logoRunning.store(false);
    }

    static String cleanAkashvaniText(const char* raw) {
        if (!raw) return "";
        String s(raw);
        s.replace("\xE2\x80\x8B", ""); // Strip UTF-8 zero-width space (\u200b)
        s.trim();
        return s;
    }

    static void writeJsonEscaped(File& f, const char* s) {
        char   buf[256];
        size_t len = 0;
        buf[len++] = '"';
        if (s) {
            while (*s) {
                unsigned char ch = (unsigned char)*s++;
                if (len + 2 >= sizeof(buf)) { f.write(reinterpret_cast<const uint8_t*>(buf), len); len = 0; }
                if (ch == '"' || ch == '\\') {
                    buf[len++] = '\\';
                    buf[len++] = (char)ch;
                } else if (ch >= 0x20) {
                    buf[len++] = (char)ch;
                }
            }
        }
        if (len + 1 >= sizeof(buf)) { f.write(reinterpret_cast<const uint8_t*>(buf), len); len = 0; }
        buf[len++] = '"';
        f.write(reinterpret_cast<const uint8_t*>(buf), len);
    }

    int syncAirFromGithub(uint32_t& totalStations, uint16_t& okLists) {
        while ((s_f_recording || recorder.running) && !s_f_otaRunning) vTaskDelay(pdMS_TO_TICKS(250));
        if (!WiFi.isConnected() || s_f_otaRunning) return 0;

        setStatus("Syncing Akashvani (GitHub)...");

        struct AirSource {
            const char* host;
            const char* path;
            uint8_t     retries;
            uint32_t    connTimeoutMs;
        };
        const AirSource sources[] = {
            {"raw.githubusercontent.com", "/vj4mqntm/Akashvani/main/stations.json",   2, 5000},
            {"cdn.jsdelivr.net",          "/gh/vj4mqntm/Akashvani@main/stations.json", 2, 6000},
            {"raw.githubusercontent.com", "/codito/akashvani/master/stations.json",    1, 5000},
            {"cdn.jsdelivr.net",          "/gh/codito/akashvani@master/stations.json", 2, 6000}
        };

        constexpr size_t kMaxBytes = 512 * 1024;
        char*  buf       = nullptr;
        size_t len       = 0;
        bool   fetchedOk = false;

        for (size_t s = 0; s < (sizeof(sources) / sizeof(sources[0])) && !fetchedOk && !s_f_otaRunning; s++) {
            const char* host = sources[s].host;
            const char* path = sources[s].path;

            NetworkClientSecure tls;
            tls.setInsecure();
            tls.setHandshakeTimeout(12);
            tls.setTimeout(1500);

            bool connected = false;
            for (uint8_t attempt = 1; attempt <= sources[s].retries && !connected && !s_f_otaRunning; attempt++) {
                esp_log_level_set("*", ESP_LOG_NONE);
                connected = tls.connect(host, 443, sources[s].connTimeoutMs);
                esp_log_level_set("*", ESP_LOG_WARN);
                if (!connected && attempt < sources[s].retries) {
                    vTaskDelay(pdMS_TO_TICKS(300 * attempt));
                }
            }
            if (!connected) {
                tls.stop();
                continue;
            }

            tls.printf("GET %s HTTP/1.0\r\n"
                       "Host: %s\r\n"
                       "User-Agent: WebRadioOS/6.7\r\n"
                       "Accept: application/json\r\n"
                       "Connection: close\r\n\r\n",
                       path, host);

            uint32_t tWait = millis();
            while (tls.connected() && !tls.available() && (millis() - tWait) < 6000UL) {
                vTaskDelay(pdMS_TO_TICKS(10));
            }

            String statusLine = tls.readStringUntil('\n');
            if (statusLine.indexOf("200") < 0) {
                tls.stop();
                printfln(s_tag.action, ANSI_ESC_YELLOW "AIR source HTTP error ({}): https://{}{}", statusLine.c_str(), host, path);
                continue;
            }

            while (tls.connected()) {
                String hdr = tls.readStringUntil('\n');
                if (hdr == "\r" || hdr.length() == 0) break;
            }

            if (!buf) {
                buf = (char*)ps_malloc(kMaxBytes);
                if (!buf) buf = (char*)malloc(kMaxBytes);
                if (!buf) {
                    tls.stop();
                    return 0;
                }
            }

            len = 0;
            uint32_t lastRx = millis();
            while ((tls.connected() || tls.available()) && (len + 1 < kMaxBytes)) {
                int avail = tls.available();
                if (avail > 0) {
                    size_t rem    = kMaxBytes - 1 - len;
                    int    toRead = ((size_t)avail < rem) ? avail : (int)rem;
                    int    n      = tls.read((uint8_t*)(buf + len), toRead);
                    if (n > 0) {
                        len += (size_t)n;
                        lastRx = millis();
                    }
                } else {
                    if (millis() - lastRx > 8000) break;
                    vTaskDelay(pdMS_TO_TICKS(2));
                }
            }
            tls.stop();
            buf[len] = '\0';

            if (len >= 64) {
                fetchedOk = true;
                printfln(s_tag.action, ANSI_ESC_GREEN "AIR GitHub sync source: https://{}{}", host, path);
            }
        }

        if (!fetchedOk || !buf) {
            if (buf) free(buf);
            printfln(s_tag.action, ANSI_ESC_YELLOW "AIR GitHub sync: all sources failed");
            return 0;
        }

        cJSON* root = cJSON_Parse(buf);
        free(buf);
        if (!root || !cJSON_IsArray(root)) {
            if (root) cJSON_Delete(root);
            printfln(s_tag.action, ANSI_ESC_YELLOW "AIR GitHub sync: JSON parse failed");
            return 0;
        }

        if (!SD_MMC.exists("/Stations")) SD_MMC.mkdir("/Stations");
        const char* tmpPath = "/Stations/AIR.json.tmp";
        const char* dstPath = "/Stations/AIR.json";
        File f = SD_MMC.open(tmpPath, FILE_WRITE);
        if (!f) {
            cJSON_Delete(root);
            return 0;
        }

        f.print("[\n");
        int    count = 0;
        std::vector<uint32_t> seenAirUrls;
        cJSON* item  = nullptr;
        cJSON_ArrayForEach(item, root) {
            cJSON* jName  = cJSON_GetObjectItemCaseSensitive(item, "name");
            cJSON* jUrl   = cJSON_GetObjectItemCaseSensitive(item, "stream_url");
            cJSON* jEpgId = cJSON_GetObjectItemCaseSensitive(item, "epg_id");
            if (!cJSON_IsString(jName) || !cJSON_IsString(jUrl)) continue;
            String name  = cleanAkashvaniText(jName->valuestring);
            String url   = cleanAkashvaniText(jUrl->valuestring);
            String epgId = cJSON_IsString(jEpgId) ? cleanAkashvaniText(jEpgId->valuestring) : "";
            if (name.length() == 0 || url.length() < 8) continue;
            if (name.equals("VBS Panaji") && epgId.equals("85")) continue;
            uint32_t uh = fnv1aHash(extractAirUrlKey(url.c_str()).c_str());
            if (std::find(seenAirUrls.begin(), seenAirUrls.end(), uh) != seenAirUrls.end()) continue;
            seenAirUrls.push_back(uh);
            if (count > 0) f.print(",\n");
            f.print("  [\"\", \"IN\", ");
            writeJsonEscaped(f, name.c_str());
            f.print(", ");
            writeJsonEscaped(f, url.c_str());
            f.print("]");
            count++;
        }
        f.print("\n]\n");
        f.flush();
        f.close();
        cJSON_Delete(root);

        if (count < 20) {
            SD_MMC.remove(tmpPath);
            printfln(s_tag.action, ANSI_ESC_YELLOW "AIR GitHub sync aborted: only {} stations", count);
            return 0;
        }

        if (SD_MMC.exists(dstPath)) SD_MMC.remove(dstPath);
        if (!SD_MMC.rename(tmpPath, dstPath)) {
            SD_MMC.remove(tmpPath);
            return 0;
        }

        totalStations += (uint32_t)count;
        okLists++;
        // Reload deferred until full sync finishes
        printfln(s_tag.action, ANSI_ESC_GREEN "AIR GitHub sync complete: {} stations saved to /Stations/AIR.json", count);
        return count;
    }
    static void syncTaskTrampoline(void* arg) {
        static_cast<RadioBrowserSync*>(arg)->runSyncWorker();
        vTaskDelete(nullptr);
    }

    void runSyncWorker() {
        constexpr size_t kObjBufSize = 8192;
        char*            objBuf = (char*)ps_malloc(kObjBufSize);
        if (!objBuf) objBuf = (char*)malloc(kObjBufSize);
        if (!objBuf) {
            setStatus("Sync failed: out of memory");
            m_running.store(false);
            return;
        }

        std::vector<CountryJob> jobs;
        loadConfig(jobs);

        if (m_modeAll) {
            setStatus("Fetching worldwide country list...");
            if (!fetchAllCountryJobs(jobs, objBuf, kObjBufSize)) {
                free(objBuf);
                setStatus("Sync failed: could not load countries");
                m_running.store(false);
                return;
            }
        }

        if (jobs.empty()) {
            free(objBuf);
            setStatus("Sync skipped: no countries found");
            m_running.store(false);
            return;
        }

        printfln(s_tag.action, ANSI_ESC_CYAN "RadioBrowser sync started ({}) - {} countries", m_triggerReason, jobs.size());
        setStatus("Syncing %u countries...", (unsigned)jobs.size());

        uint32_t totalStations = 0;
        uint16_t okLists = 0;
        syncAirFromGithub(totalStations, okLists);

        std::vector<size_t> retryJobs;
        for (size_t i = 0; i < jobs.size(); i++) {
            while ((s_f_recording || recorder.running) && !s_f_otaRunning) vTaskDelay(pdMS_TO_TICKS(250));
            if (s_f_otaRunning) break;
            setStatus("Syncing %s (%u/%u)...", jobs[i].fileName, (unsigned)(i + 1), (unsigned)jobs.size());
            int cnt = syncOneCountry(jobs[i], objBuf, kObjBufSize);
            if (cnt > 0) {
                totalStations += (uint32_t)cnt;
                okLists++;
            } else {
                retryJobs.push_back(i);
            }
            if (i == 0) {
                syncIndianLanguages(objBuf, kObjBufSize, totalStations, okLists);
            }
            vTaskDelay(pdMS_TO_TICKS(250));
        }
        if (!retryJobs.empty() && !s_f_otaRunning) {
            printfln(s_tag.action, ANSI_ESC_CYAN "RadioBrowser: retrying {} skipped countries...", retryJobs.size());
            vTaskDelay(pdMS_TO_TICKS(5000));
            for (size_t r = 0; r < retryJobs.size() && !s_f_otaRunning; r++) {
                while ((s_f_recording || recorder.running) && !s_f_otaRunning) vTaskDelay(pdMS_TO_TICKS(250));
                if (s_f_otaRunning) break;
                size_t idx = retryJobs[r];
                setStatus("Retrying %s (%u/%u)...", jobs[idx].fileName, (unsigned)(r + 1), (unsigned)retryJobs.size());
                int cnt = syncOneCountry(jobs[idx], objBuf, kObjBufSize);
                if (cnt > 0) {
                    totalStations += (uint32_t)cnt;
                    okLists++;
                }
                vTaskDelay(pdMS_TO_TICKS(600));
            }
        }
        free(objBuf);

        if (okLists > 0) {
            time_t now = time(nullptr);
            saveSyncState((now > 1700000000) ? (int64_t)now : m_lastSyncEpoch.load(),
                          m_serverStations.load(), totalStations);
            setStatus("Synced %u stations across %u lists", (unsigned)totalStations, (unsigned)okLists);
            printfln(s_tag.action, ANSI_ESC_GREEN "RadioBrowser sync complete: {} stations across {} lists", totalStations, okLists);
            m_completedFlag.store(true);
        } else {
            setStatus("Sync failed: check internet connection");
            printfln(s_tag.action, ANSI_ESC_YELLOW "RadioBrowser sync finished with 0 updated lists");
        }

        m_running.store(false);
    }

  public:
    void begin() {
        ensureDefaultConfig();
        std::vector<CountryJob> dummy;
        loadConfig(dummy);
        loadSyncState();
        // Deferred to syncIndianLanguages() to avoid 236-file SD scan on every boot
    }

    bool     isRunning() const         { return m_running.load(); }
    int64_t  getLastSyncEpoch() const  { return m_lastSyncEpoch.load(); }
    uint32_t getServerStations() const { return m_serverStations.load(); }
    uint32_t getSyncedStations() const { return m_syncedStations.load(); }
    uint16_t getMaxPerCountry() const  { return m_maxPerCountry; }
    bool     isModeAll() const         { return m_modeAll; }

    uint32_t getDeviceTotalStations() const {
        uint32_t sum  = 0;
        uint16_t gCnt = staMgnt.getGroupCount();
        for (uint16_t i = 0; i < gCnt; i++) sum += staMgnt.getGroupStationCount(i);
        return sum;
    }

    ps_ptr<char> getSyncInfoJson() const {
        ps_ptr<char> j;
        j.assign("{");
        j.appendf("\"lastSync\":\"{}\",", getLastSyncText());
        j.appendf("\"serverTotal\":{},", (unsigned long)m_serverStations.load());
        j.appendf("\"syncedTotal\":{},", (unsigned long)m_syncedStations.load());
        j.appendf("\"deviceTotal\":{},", (unsigned long)getDeviceTotalStations());
        j.appendf("\"lists\":{},", (unsigned)staMgnt.getGroupCount());
        j.appendf("\"cap\":{},", (unsigned)m_maxPerCountry);
        j.appendf("\"modeAll\":{},", m_modeAll ? "true" : "false");
        j.appendf("\"minStations\":{}", (unsigned)m_minStations);
        j.append("}");
        return j;
    }

    ps_ptr<char> getLastSyncText() const {
        int64_t ep = m_lastSyncEpoch.load();
        if (ep <= 1700000000LL) return ps_ptr<char>("Never");
        time_t    ts = static_cast<time_t>(ep);
        struct tm ti {};
        localtime_r(&ts, &ti);
        static constexpr const char* kMon[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        const char* mon = (ti.tm_mon >= 0 && ti.tm_mon < 12) ? kMon[ti.tm_mon] : "???";
        ps_ptr<char> out;
        out.assignf("{:02} {} {:04} {:02}:{:02}", ti.tm_mday, mon, ti.tm_year + 1900, ti.tm_hour, ti.tm_min);
        return out;
    }

    ps_ptr<char> getStatus() {
        std::lock_guard<std::mutex> lock(m_statusMutex);
        return ps_ptr<char>(m_statusMsg);
    }

    bool startSyncTask(const char* reason) {
        if (m_running.load()) return false;
        if (s_f_recording || recorder.running || s_f_otaRunning) return false;
        if (!WiFi.isConnected()) return false;

        m_running.store(true);
        m_lastAttemptMs = millis();
        snprintf(m_triggerReason, sizeof(m_triggerReason), "%s", reason ? reason : "Manual");

        BaseType_t res = xTaskCreatePinnedToCore(syncTaskTrampoline, "rbSync", 16384, this, 1, nullptr, 1);
        if (res != pdPASS) {
            m_running.store(false);
            setStatus("Sync task failed to start");
            return false;
        }
        return true;
    }

    bool requestAutoSync(const char* reason) {
        if (m_running.load()) return false;
        if (s_f_recording || recorder.running || s_f_otaRunning) return false;
        if (!WiFi.isConnected()) return false;
        if (m_lastAttemptMs != 0 && (millis() - m_lastAttemptMs) < 300000UL) return false;

        std::vector<CountryJob> dummy;
        loadConfig(dummy);

        bool due = false;
        if (s_f_rtc) {
            time_t  now = time(nullptr);
            int64_t last = readLastSyncEpoch();
            if (now > 1700000000 && (last == 0 || (now - last) >= (int64_t)m_intervalHours * 3600LL)) {
                due = true;
            }
        }
        if (!due && !SD_MMC.exists(kStatePath)) due = true;
        if (!due) return false;
        return startSyncTask(reason);
    }

    bool requestManualSync(const char* reason = "Manual") {
        return startSyncTask(reason);
    }

    // On-the-fly lookup of fresh working AIR/Akashvani URLs when a saved link expires (404/403/410)
    size_t findAirCandidateUrls(const char* stationName, const char* deadUrl1, const char* deadUrl2,
                                std::vector<ps_ptr<char>>& outCandidates, size_t maxOut = 5) {
        outCandidates.clear();
        if (!stationName || stationName[0] == '\0' || !WiFi.isConnected()) return 0;

        char* objBuf = static_cast<char*>(ps_malloc(4096));
        if (!objBuf) objBuf = static_cast<char*>(malloc(4096));
        if (!objBuf) return 0;

        // Clean station name (strip trailing parentheticals/brackets)
        char clean[96] = {0};
        size_t cl = 0;
        for (const char* p = stationName; *p && cl + 1 < sizeof(clean); p++) {
            if (*p == '(' || *p == '[' || *p == '|') break;
            if (*p == ' ' && (cl == 0 || clean[cl - 1] == ' ')) continue;
            clean[cl++] = *p;
        }
        while (cl > 0 && (clean[cl - 1] == ' ' || clean[cl - 1] == '-')) clean[--cl] = '\0';

        // Build up to 3 progressive search terms: exact, AIR<->Akashvani swap, and core channel/city name
        char queries[3][96];
        bool requireAirTag[3] = {false, false, true};
        size_t qCnt = 0;

        auto pushQuery = [&](const char* q, bool needTag) {
            if (!q || strlen(q) < 3 || qCnt >= 3) return;
            for (size_t i = 0; i < qCnt; i++) {
                if (strcasecmp(queries[i], q) == 0) return;
            }
            snprintf(queries[qCnt], sizeof(queries[qCnt]), "%.95s", q);
            requireAirTag[qCnt] = needTag;
            qCnt++;
        };

        pushQuery(clean, false);

        const char* core = clean;
        if (strncasecmp(clean, "All India Radio ", 16) == 0) {
            core = clean + 16;
            char alt[96];
            snprintf(alt, sizeof(alt), "Akashvani %.85s", core);
            pushQuery(alt, false);
        } else if (strncasecmp(clean, "AIR ", 4) == 0) {
            core = clean + 4;
            char alt[96];
            snprintf(alt, sizeof(alt), "Akashvani %.85s", core);
            pushQuery(alt, false);
        } else if (strncasecmp(clean, "Akashvani ", 10) == 0) {
            core = clean + 10;
            char alt[96];
            snprintf(alt, sizeof(alt), "AIR %.90s", core);
            pushQuery(alt, false);
        } else if (strncasecmp(clean, "Aakashvani ", 11) == 0) {
            core = clean + 11;
            char alt[96];
            snprintf(alt, sizeof(alt), "AIR %.90s", core);
            pushQuery(alt, false);
        }
        while (*core == ' ' || *core == '-') core++;

        // Strip trailing frequency words (e.g. "AM 999 Khz", "FM 102.8") for the core fallback query
        char coreTrim[96] = {0};
        snprintf(coreTrim, sizeof(coreTrim), "%.95s", core);
        for (char* p = coreTrim; *p; p++) {
            if (isdigit((unsigned char)*p) && p > coreTrim && *(p - 1) == ' ') {
                *(p - 1) = '\0';
                break;
            }
        }
        size_t ctLen = strlen(coreTrim);
        while (ctLen > 0 && (coreTrim[ctLen - 1] == ' ' || coreTrim[ctLen - 1] == '-')) coreTrim[--ctLen] = '\0';
        pushQuery(coreTrim, true);

        std::vector<uint32_t> seenHashes;
        if (deadUrl1 && deadUrl1[0]) seenHashes.push_back(fnv1aHash(deadUrl1));
        if (deadUrl2 && deadUrl2[0]) seenHashes.push_back(fnv1aHash(deadUrl2));

        for (size_t q = 0; q < qCnt && outCandidates.size() < maxOut; q++) {
            char enc[240];
            urlEncode(queries[q], enc, sizeof(enc));
            char reqPath[340];
            snprintf(reqPath, sizeof(reqPath),
                     "/json/stations/search?name=%s&countrycode=IN&hidebroken=true&order=votes&reverse=true&limit=12",
                     enc);

            for (size_t m = 0; m < 2; m++) {
                NetworkClientSecure tls;
                tls.useBuiltinCACertBundle();
                tls.setHandshakeTimeout(12);
                tls.setTimeout(1500);
                bool ok = tls.connect(kMirrors[m], 443);
                if (!ok) continue;

                tls.printf("GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: WebRadioOS/6.7\r\nAccept: application/json\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n",
                           reqPath, kMirrors[m]);

                BufferedReader reader(&tls);
                reader.idleTimeoutMs = 4500;
                char hdr[256];
                if (!reader.readHeaderLine(hdr, sizeof(hdr)) || strstr(hdr, " 200 ") == nullptr) {
                    tls.stop();
                    continue;
                }
                bool chunked = false;
                while (reader.readHeaderLine(hdr, sizeof(hdr))) {
                    if (hdr[0] == '\0') break;
                    if (containsICase(hdr, "transfer-encoding:") && containsICase(hdr, "chunked")) chunked = true;
                }
                reader.isChunked = chunked;

                while (outCandidates.size() < maxOut) {
                    int c = reader.nextByte();
                    while (c >= 0 && c != '{') c = reader.nextByte();
                    if (c < 0) break;

                    size_t len = 0;
                    int    depth = 1;
                    bool   inStr = false, esc = false, overflow = false;
                    objBuf[len++] = '{';
                    while (depth > 0) {
                        c = reader.nextByte();
                        if (c < 0) break;
                        if (len + 1 < 4096) objBuf[len++] = (char)c;
                        else                overflow = true;
                        if (inStr) {
                            if (esc) esc = false;
                            else if (c == '\\') esc = true;
                            else if (c == '\"') inStr = false;
                        } else {
                            if (c == '\"') inStr = true;
                            else if (c == '{') depth++;
                            else if (c == '}') depth--;
                        }
                    }
                    if (depth != 0) break;
                    if (overflow) continue;
                    objBuf[len] = '\0';

                    if (extractJsonInt(objBuf, "lastcheckok", 0) != 1) continue;
                    if (extractJsonInt(objBuf, "ssl_error", 0) != 0) continue;

                    char codec[24];
                    extractJsonString(objBuf, "codec", codec, sizeof(codec), false);
                    if (!isSupportedCodec(codec)) continue;

                    char rName[96], rTags[128], rHome[128], rUrl[320], rRes[320];
                    extractJsonString(objBuf, "name", rName, sizeof(rName), false);
                    extractJsonString(objBuf, "tags", rTags, sizeof(rTags), false);
                    extractJsonString(objBuf, "homepage", rHome, sizeof(rHome), true);
                    extractJsonString(objBuf, "url", rUrl, sizeof(rUrl), true);
                    extractJsonString(objBuf, "url_resolved", rRes, sizeof(rRes), true);

                    if (requireAirTag[q]) {
                        bool looksAir = containsICase(rName, "air") || containsICase(rName, "akashvani") ||
                                        containsICase(rName, "aakashvani") || containsICase(rName, "vividh") ||
                                        containsICase(rName, "fm gold") || containsICase(rName, "fm rainbow") ||
                                        containsICase(rTags, "akashvani") || containsICase(rTags, "prasar") ||
                                        containsICase(rHome, "wavespb") || containsICase(rHome, "prasar") ||
                                        containsICase(rUrl, "wavespb") || containsICase(rRes, "cloudfront.net");
                        if (!looksAir) continue;
                    }

                    // Prefer durable radio.wavespb.com redirector when available; otherwise url_resolved -> url
                    const char* pick = nullptr;
                    if (containsICase(rUrl, "wavespb.com") && strncasecmp(rUrl, "http", 4) == 0) pick = rUrl;
                    else if (strncasecmp(rRes, "http://", 7) == 0 || strncasecmp(rRes, "https://", 8) == 0) pick = rRes;
                    else if (strncasecmp(rUrl, "http://", 7) == 0 || strncasecmp(rUrl, "https://", 8) == 0) pick = rUrl;
                    if (!pick) continue;

                    uint32_t h = fnv1aHash(pick);
                    bool dup = false;
                    for (uint32_t prev : seenHashes) {
                        if (prev == h) { dup = true; break; }
                    }
                    if (dup) continue;

                    seenHashes.push_back(h);
                    ps_ptr<char> cand;
                    cand.assign(pick);
                    outCandidates.push_back(cand);
                }
                tls.stop();
                break;
            }
           if (outCandidates.size() >= 3) break; // Gather up to 3 candidates across AIR/Akashvani variants
        }

        free(objBuf);
        return outCandidates.size();
    }

    void requestStationLogo(const char* stationName, const char* streamUrl) {
        if (!m_fetchLogos) return;
        if (m_running.load() || m_logoRunning.load() || s_f_recording || recorder.running || s_f_otaRunning) return;
        if (!WiFi.isConnected()) return;
        if (!isSafeFilename(stationName)) return;

        uint32_t h = fnv1aHash(stationName);
        for (uint32_t prev : m_logoTried) {
            if (prev == h) return; // Already checked this station in this boot
        }
        if (m_logoTried.size() > 200) m_logoTried.clear();
        m_logoTried.push_back(h);

        m_logoRunning.store(true);
        snprintf(m_logoJob.stationName, sizeof(m_logoJob.stationName), "%s", stationName);
        snprintf(m_logoJob.streamUrl, sizeof(m_logoJob.streamUrl), "%s", streamUrl ? streamUrl : "");

        if (xTaskCreatePinnedToCore(logoTaskTrampoline, "rbLogo", 20480, this, 1, nullptr, 1) != pdPASS) {
            m_logoRunning.store(false);
        }
    }

    void loop() {
        if (m_statusDirty.exchange(false)) {
            ps_ptr<char> st = getStatus();
            webSrv.send("syncStatus=", st);
            cls_weather.setSyncStatus(m_running.load() ? st : ps_ptr<char>(""));
        }
        if (m_infoDirty.exchange(false)) {
            webSrv.send("syncInfo=", getSyncInfoJson());
        }
        if (m_completedFlag.exchange(false)) {
            s_f_stationsChanged = true;
        }
        if (m_logoReadyFlag.exchange(false)) {
            s_f_reloadLogo = true;
        }
    }
};

RadioBrowserSync rbSync;