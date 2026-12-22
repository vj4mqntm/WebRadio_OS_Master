#pragma once

#include "Audio.h"
#include "Arduino.h"
#include "common.h"

// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// 📌📌📌  S D _ C O N T E N T   📌📌📌
// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
class SD_content {

  private:
    struct FileInfo {
        int32_t      fileSize;
        ps_ptr<char> fileName;
        ps_ptr<char> filePath;

        FileInfo(int32_t fs, ps_ptr<char> fn, ps_ptr<char> fp) : fileSize(fs), fileName(fn), filePath(fp) {}

        ~FileInfo() = default;
        FileInfo(const FileInfo&) = default;
        FileInfo& operator=(const FileInfo&) = default;
    };
    std::vector<FileInfo> m_files;
    ps_ptr<char>          m_buff;
    ps_ptr<char>          m_lastConnectedFile = "";
    ps_ptr<char>          m_lastConnectedFolder = "";
    ps_ptr<char>          m_lastConnectedFileName = "";
    ps_ptr<char>          m_JSONstr;

  public:
    SD_content() { m_files.clear(); }
    ~SD_content() {
        m_files.clear();
        m_JSONstr.reset();
        m_lastConnectedFile.reset();
        m_lastConnectedFolder.reset();
        m_lastConnectedFileName.reset();
    }

    bool listFilesInDir(ps_ptr<char> path, boolean audioFilesOnly, boolean withoutDirs) {
        m_files.clear();

        if (!SD_MMC.exists(path.c_get())) {
            printfln(s_tag.sd_card, ANSI_ESC_RED "SD_MMC/{} not exist", path);
            return false;
        }

        File masterFile = SD_MMC.open(path.c_get());

        if (!masterFile || !masterFile.isDirectory()) {
            printfln(s_tag.sd_card, ANSI_ESC_RED "SD_MMC/{} is not a directory", path);
            masterFile.close();
            return false;
        }

        while (true) {
            File slaveFile = masterFile.openNextFile();
            if (!slaveFile) break;

            if (slaveFile.isDirectory()) {
                if (!withoutDirs) {
                    ps_ptr<char> filePath = slaveFile.path();
                    filePath.append("/");

                    m_files.emplace_back(-1, slaveFile.name(), filePath);
                }
            } else {
                ps_ptr<char> name = slaveFile.name();
                if (!audioFilesOnly ||         //
                    name.ends_with(".mp3") ||  //
                    name.ends_with(".aac") ||  //
                    name.ends_with(".m4a") ||  //
                    name.ends_with(".wav") ||  //
                    name.ends_with(".m3u") ||  //
                    name.ends_with(".flac") || //
                    name.ends_with(".opus") || //
                    name.ends_with(".ogg")) {  //

                    m_files.emplace_back( //
                        slaveFile.size(), //
                        slaveFile.name(), //
                        slaveFile.path()  //
                    );
                }
            }
            slaveFile.close();
        }
        sort();
        masterFile.close();
        return true;
    }

    bool isDir(uint16_t idx) {
        if (idx >= m_files.size()) {
            MWR_LOG_ERROR("idx {} is oor, max = {}", idx, m_files.size() - 1);
            return false;
        }

        return m_files[idx].fileSize == -1; // -1 means dir
    }

    size_t getSize() { return m_files.size(); }

    ps_ptr<char> getColouredSStringByIndex(uint16_t idx) {
        if (m_files.size() == 0) {
            MWR_LOG_WARN("m_files.size() is 0");
            return "";
        }
        if (m_files.size() < idx + 1) {
            MWR_LOG_WARN("idx {} is oor, max = {}", idx, m_files.size());
            return "";
        }
        if (m_files[idx].fileSize == -1) return m_files[idx].fileName;                            // directory
        m_buff.assignf("{}" ANSI_ESC_YELLOW " {}", m_files[idx].fileName, m_files[idx].fileSize); // file
        return m_buff;
    }

    ps_ptr<char> getFileNameByIndex(uint16_t idx) {
        if (idx >= m_files.size()) {
            MWR_LOG_WARN("idx {} is oor, size = {}", idx, m_files.size());
            return "";
        }
        return m_files[idx].fileName;
    }

    int32_t getFileSizeByIndex(uint16_t idx) {
        if (idx >= m_files.size()) {
            MWR_LOG_WARN("idx {} is oor, size = {}", idx, m_files.size());
            return 0;
        }
        return m_files[idx].fileSize; // returns -1 for dirs
    }

    ps_ptr<char> getFilePathByIndex(uint16_t idx) {
        if (idx >= m_files.size()) {
            MWR_LOG_WARN("idx {} is oor, size = {}", idx, m_files.size());
            return "";
        }
        /*
            dir_a
                dir_b
                    file_a
                    file_b
                file_c
                file_d

            getFilePathByIndex(0) returns "/dir_a/"
            getFilePathByIndex(3) returns "/dir_a/dir_b/file_b"
            getFilePathByIndex(5) returns "/dir_a/file_d"
        */
        return m_files[idx].filePath;
    }

    ps_ptr<char> getFileFolderByIndex(uint16_t idx) {
        if (idx >= m_files.size()) {
            MWR_LOG_WARN("idx {} is oor, size = {}", idx, m_files.size());
            return "";
        }
        /*
            dir_a
                dir_b
                    file_a
                    file_b
                file_c
                file_d

            getFileFolderByIndex(0) returns "/dir_a/"
            getFileFolderByIndex(1) returns "/dir_a/dir_b/"
            getFileFolderByIndex(5) returns "/dir_a/"
        */
        if (isDir(idx)) return m_files[idx].filePath;
        int lastSlashIndex = m_files[idx].filePath.last_index_of('/');
        if (lastSlashIndex < 0) return "/";
        m_buff = m_files[idx].filePath;
        m_buff[lastSlashIndex + 1] = '\0';
        return m_buff;
    }

    int16_t getIndexByName(ps_ptr<char> path) {
        /*
            dir_a
                dir_b
                    file_a
                    file_b
                file_c
                file_d

            getIndexByName("/dir_a") returns 0
            getIndexByName("/dir_a/dir_b/file_b") returns 3
            getIndexByName("/dir_a/dir_b/file_y") returns -1
        */
        if (!path.valid()) return -1;
        for (int i = 0; i < m_files.size(); i++) {
            if (m_files[i].filePath.equals(path)) { return i; }
        }
        return -1;
    }

    uint16_t getNextAudioFile(uint16_t currIdx) { // assume listFilesInDir with "audioFilesOnly"
        if (m_files.empty()) return 0;
        if (currIdx >= m_files.size()) currIdx = m_files.size() - 1;
        uint16_t newIdx = currIdx;
        while (true) {
            newIdx++;
            if (newIdx >= m_files.size()) newIdx = 0;
            if (newIdx == currIdx) break;                           // avoid an infinite loop
            if (!m_files[newIdx].fileName.ends_with(".m3u")) break; // skip m3u files
        }
        return newIdx;
    }

    uint16_t getPrevAudioFile(uint16_t currIdx) { // assume listFilesInDir with "audioFilesOnly"
        if (m_files.empty()) return 0;
        if (currIdx >= m_files.size()) currIdx = m_files.size() - 1;
        uint16_t newIdx = currIdx;
        while (true) {
            if (newIdx == 0) {
                newIdx = m_files.size() - 1;
            } else {
                --newIdx;
            }
            if (newIdx == currIdx) break;                           // avoid an infinite loop
            if (!m_files[newIdx].fileName.ends_with(".m3u")) break; // skip m3u files
        }
        return newIdx;
    }

    void setLastConnectedFile(ps_ptr<char> lastconnectedItem) {
        /*  lastconnectedItem                       m_lastConnectedFolder       m_lastConnectedFileName     m_lastConnectedFile
            "xyz/chicken.wav"                       "/audiofiles/"              {}                          "/audiofiles/"                      // does not start with "/"
            "/audiofiles/wavfiles/chickenwav"       "/audiofiles/wavfiles/"     {}                          "/audiofiles/wavfiles/"             // file has no extension
            "/audiofiles/wavfiles/.wav"             "/audiofiles/wavfiles/"     {}                          "/audiofiles/wavfiles/"             // file has no name
            "/chicken.wav"                          "/"                         "chicken.wav"               "/chicken.wav"                      // we have no folder
            "/audiofiles/wavfiles/"                 "/audiofiles/wavfiles/"     {}                          "/audiofiles/wavfiles/"             // we have no file
            "/audiofiles/wavfiles/chicken.wav"      "/audiofiles/wavfiles/"     "chicken.wav"               "/audiofiles/wavfiles/chicken.wav"
        */
        int posFirst = 0, posLast = 0, posDot = 0;

        if (!lastconnectedItem.valid()) { goto exit; } // guard, lastconnectedItem == NULL

        posFirst = lastconnectedItem.index_of("/", 0);
        if (posFirst != 0) { // guard, does not start with /
            m_lastConnectedFolder.assign("/audiofiles/");
            m_lastConnectedFileName.reset();
            goto exit;
        }

        posLast = lastconnectedItem.last_index_of('/');
        if (posFirst == posLast) { // we have no folder
            m_lastConnectedFolder = "/";
        } else {
            m_lastConnectedFolder = lastconnectedItem.substr(0, posLast + 1);
        }

        posDot = lastconnectedItem.index_of('.', posLast);
        if (posDot == -1) { // file has no extension
            m_lastConnectedFileName.reset();
        } else {
            if (posDot == posLast + 1) {
                m_lastConnectedFileName.reset(); // extension without name
            } else {
                m_lastConnectedFileName = lastconnectedItem.substr(posLast + 1); // fileName exists
            }
        }

    exit:
        m_lastConnectedFile.clone_from(m_lastConnectedFolder);
        m_lastConnectedFile.append(m_lastConnectedFileName);
        MWR_LOG_DEBUG("lastconnectedItem {}", lastconnectedItem);
        MWR_LOG_DEBUG("m_lastConnectedFolder {}", m_lastConnectedFolder);
        MWR_LOG_DEBUG("m_lastConnectedFileName {}", m_lastConnectedFileName);
        MWR_LOG_DEBUG("lastConnectedFile {}", m_lastConnectedFile);

        listFilesInDir(m_lastConnectedFolder, true, false);
    }

    ps_ptr<char> getLastConnectedFolder() { return m_lastConnectedFolder; }
    ps_ptr<char> getLastConnectedFileName() { return m_lastConnectedFileName; }

    int16_t getPosByFileName(ps_ptr<char> fileName) {
        for (size_t i = 0; i < m_files.size(); i++) {
            if (m_files[i].fileName == fileName) return i; // fileName e.g. "file.mp3"
        }
        return -1;
    }

    ps_ptr<char> stringifyDirContent(ps_ptr<char> path) {
        /*
                Music/
                Pictures/
                song.mp3
                test.flac

                [
                  {"name":"Music","dir":true,"size":0},
                  {"name":"Pictures","dir":true,"size":0},
                  {"name":"song.mp3","dir":false,"size":123456},
                  {"name":"test.flac","dir":false,"size":654321}
                ]
        */

        if (!listFilesInDir(path, false, false)) return "[]";
        m_JSONstr.assign("[");
        bool first = true;
        for (size_t i = 0; i < m_files.size(); ++i) {
            if (m_files[i].fileName.starts_with(".")) continue;
            if (!first) m_JSONstr.append(",");
            first = false;
            m_JSONstr.append("{\"name\":\"");
            for (const char* p = m_files[i].fileName.c_get(); p && *p; p++) {
                if (*p == '"' || *p == '\\') m_JSONstr.append("\\");
                if ((unsigned char)*p >= 0x20) { char b[2] = {*p, '\0'}; m_JSONstr.append(b); }
            }
            m_JSONstr.append("\",\"dir\":");
            if (isDir(i)) {
                m_JSONstr.append("true,\"size\":0");
            } else {
                m_JSONstr.appendf("false,\"size\":{}", m_files[i].fileSize);
            }
            m_JSONstr.append("}");
        }
        m_JSONstr.append("]");
        return m_JSONstr;
    }

  private:
    void sort() {
        std::sort(m_files.begin(), m_files.end(), [](const FileInfo& a, const FileInfo& b) {
            // Zuerst nach Ordner vs. Datei sortieren
            if (a.fileSize == -1 && b.fileSize != -1) {
                return true; // a ist Ordner, b ist Datei
            }
            if (a.fileSize != -1 && b.fileSize == -1) {
                return false; // a ist Datei, b ist Ordner
            }
            // Wenn beide entweder Ordner oder beide Dateien sind, alphabetisch sortieren
            return strcmp(a.fileName.get(), b.fileName.get()) < 0;
        });
    }
};

// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// 📌📌📌  S T A T I O N S M A N A G E M E N T    📌📌📌
// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
  class stationManagement {
  public:
    struct StationGroup {
        ps_ptr<char> displayName;
        ps_ptr<char> filePath;
        uint16_t     count = 0;
        uint32_t     indexStart = 0;
        uint32_t     indexCount = 0;
    };

  private:
    struct sta {
        std::vector<uint8_t>      fav;
        std::vector<uint16_t>     favStaNr;
        std::vector<ps_ptr<char>> country;
        std::vector<ps_ptr<char>> name;
        std::vector<ps_ptr<char>> url;
    } m_stations, m_browse;

    struct SearchEntry {
        uint32_t nameOff;
        uint16_t staNr;
        uint16_t nameLen;
        char     cc[4];
    };
    std::vector<StationGroup> m_groups;
    std::vector<SearchEntry>  m_searchEntries;
    char*                     m_searchText = nullptr;
    size_t                    m_searchTextLen = 0;
    size_t                    m_searchTextCap = 0;
    ps_ptr<char>              m_activeFile = "/Stations/AIR.json";
    ps_ptr<char>              m_browseFile = "/Stations/AIR.json";
    ps_ptr<char>              m_browseGroupName = "Stations";

    uint16_t  m_staCnt = 0;
    uint16_t  m_staFavCnt = 0;
    uint16_t  m_browseCnt = 0;
    uint16_t  m_browseFavCnt = 0;
    uint16_t* m_curStation = 0;

  public:
    stationManagement(uint16_t* curStation) {
        clearStations(m_stations);
        clearStations(m_browse);
        m_curStation = curStation;
    }
    ~stationManagement() {
        clearStations(m_stations);
        clearStations(m_browse);
        m_groups.clear();
        clearSearchIndex();
    }

  private:
    static inline void pumpAudio() {
        if (!s_f_isWebConnected || s_f_pauseResume || s_f_otaRunning) return;
        for (uint8_t k = 0; k < 6 && audio.inBufferFilled() < 458752 && audio.inBufferFree() > 8192; k++) {
            uint32_t before = audio.inBufferFilled();
            audio.loop();
            if (audio.inBufferFilled() <= before) break;
        }
    }

    void clearStations(sta& target) {
        target.country.clear();
        target.name.clear();
        target.url.clear();
        target.fav.clear();
        target.fav.shrink_to_fit();
        target.favStaNr.clear();
        target.favStaNr.shrink_to_fit();

        target.country.push_back("unknown");
        target.name.push_back("unknown");
        target.url.push_back("unknown");
        target.fav.push_back('0');
        target.favStaNr.push_back(0);
    }

    void clearSearchIndex() {
        m_searchEntries.clear();
        if (m_searchText) { free(m_searchText); m_searchText = nullptr; }
        m_searchTextLen = 0;
        m_searchTextCap = 0;
    }

    uint32_t appendSearchText(const char* s, size_t len) {
        if (m_searchTextLen + len + 1 > m_searchTextCap) {
            size_t newCap = (m_searchTextCap == 0) ? (512UL * 1024UL) : (m_searchTextCap * 2UL);
            while (newCap < m_searchTextLen + len + 1) newCap *= 2UL;
            char* nb = static_cast<char*>(heap_caps_realloc(m_searchText, newCap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
            if (!nb) nb = static_cast<char*>(realloc(m_searchText, newCap));
            if (!nb) return UINT32_MAX;
            m_searchText    = nb;
            m_searchTextCap = newCap;
        }
        uint32_t off = static_cast<uint32_t>(m_searchTextLen);
        memcpy(m_searchText + off, s, len);
        m_searchText[off + len] = '\0';
        m_searchTextLen += len + 1;
        return off;
    }

    uint16_t indexAndCountStationsInFile(const char* path, uint32_t& outIdxStart, uint32_t& outIdxCount, uint8_t* sharedBuf = nullptr, size_t sharedBufSize = 0) {
        outIdxStart = static_cast<uint32_t>(m_searchEntries.size());
        outIdxCount = 0;
        File f = SD_MMC.open(path, "r");
        if (!f) return 0;
        uint8_t  stackBuf[512];
        uint8_t* buf     = (sharedBuf && sharedBufSize >= 512) ? sharedBuf : stackBuf;
        size_t   bufSize = (sharedBuf && sharedBufSize >= 512) ? sharedBufSize : sizeof(stackBuf);
        uint16_t staCnt  = 0;
        uint8_t  item    = 0;
        bool     inStr   = false;
        bool     esc     = false;
        char     curCc[4]   = {0};
        size_t   ccLen      = 0;
        char     curName[96] = {0};
        size_t   nameLen    = 0;
        uint8_t  chunkCnt   = 0;
        while (f.available() && staCnt < MAX_STATIONS) {
            if ((++chunkCnt & 3) == 0) { pumpAudio(); vTaskDelay(1); }
            size_t n = f.read(buf, bufSize);
            if (n == 0) break;
            for (size_t i = 0; i < n; i++) {
                char c = static_cast<char>(buf[i]);
                if (inStr) {
                    if (esc) {
                        if (item == 2 && nameLen + 1 < sizeof(curName)) curName[nameLen++] = c;
                        esc = false;
                    } else if (c == '\\') {
                        esc = true;
                    } else if (c == '"') {
                        inStr = false;
                        if (item == 1) {
                            curCc[ccLen] = '\0';
                        } else if (item == 2) {
                            curName[nameLen] = '\0';
                        } else if (item == 3) {
                            staCnt++;
                            if (nameLen > 0) {
                                uint32_t off = appendSearchText(curName, nameLen);
                                if (off != UINT32_MAX) {
                                    SearchEntry se{};
                                    se.nameOff = off;
                                    se.staNr   = staCnt;
                                    se.nameLen = static_cast<uint16_t>(nameLen);
                                    snprintf(se.cc, sizeof(se.cc), "%.3s", curCc);
                                    m_searchEntries.push_back(se);
                                    outIdxCount++;
                                }
                            }
                            if (staCnt >= MAX_STATIONS) break;
                        }
                        item = (item < 3) ? (item + 1) : 0;
                    } else {
                        if (item == 1 && ccLen + 1 < sizeof(curCc)) curCc[ccLen++] = c;
                        else if (item == 2 && nameLen + 1 < sizeof(curName)) curName[nameLen++] = c;
                    }
                } else if (c == '"') {
                    inStr = true;
                    esc   = false;
                    if (item == 1) ccLen = 0;
                    else if (item == 2) nameLen = 0;
                }
            }
        }
        f.close();
        return staCnt;
    }

    static bool containsICaseFast(const char* hay, size_t hayLen, const char* lowNeedle, size_t nLen) {
        if (!hay || !lowNeedle || nLen == 0 || nLen > hayLen) return false;
        const char first = lowNeedle[0];
        const size_t limit = hayLen - nLen;
        for (size_t i = 0; i <= limit; i++) {
            if (static_cast<char>(tolower(static_cast<unsigned char>(hay[i]))) != first) continue;
            size_t j = 1;
            while (j < nLen && static_cast<char>(tolower(static_cast<unsigned char>(hay[i + j]))) == lowNeedle[j]) j++;
            if (j == nLen) return true;
        }
        return false;
    }
    ps_ptr<char> formatGroupName(ps_ptr<char> fileName) {
        int32_t slash = fileName.last_index_of('/');
        if (slash >= 0) fileName = fileName.substr(slash + 1);
        if (fileName.strlen() > 5 && (fileName.ends_with(".json") || fileName.ends_with(".JSON"))) {
            fileName = fileName.substr(0, fileName.strlen() - 5);
        }
        fileName.replace("_", " ");
        fileName.trim();
        return fileName;
    }

    bool parseJsonToStationList(const char* path, sta& target, uint16_t& staCnt, uint16_t& favCnt) {
        clearStations(target);
        staCnt = 0;
        favCnt = 0;
        if (!path || !SD_MMC.exists(path)) { return false; }
        File file = SD_MMC.open(path, "r");
        if (!file || file.isDirectory()) {
            if (file) file.close();
            return false;
        }

        constexpr size_t kChunkSz = 4096;
        constexpr size_t kFieldSz = 1024;
        uint8_t* ioBuf    = static_cast<uint8_t*>(ps_malloc(kChunkSz));
        char*    fieldBuf = static_cast<char*>(ps_malloc(kFieldSz));
        if (!ioBuf)    ioBuf    = static_cast<uint8_t*>(malloc(kChunkSz));
        if (!fieldBuf) fieldBuf = static_cast<char*>(malloc(kFieldSz));
        if (!ioBuf || !fieldBuf) {
            if (ioBuf)    free(ioBuf);
            if (fieldBuf) free(fieldBuf);
            file.close();
            return false;
        }

        // Pre-reserve vectors based on file size (~90 bytes/entry) to minimize reallocations
        size_t est = std::min<size_t>((file.size() / 80) + 16, (size_t)MAX_STATIONS + 1);
        target.fav.reserve(est);
        target.favStaNr.reserve(est);
        target.country.reserve(est);
        target.name.reserve(est);
        target.url.reserve(est);

        uint8_t item  = 0;
        bool    inStr = false;
        bool    esc   = false;
        size_t  fLen  = 0;

        uint8_t parseChunks = 0;
        while (file.available() && staCnt < MAX_STATIONS) {
            if ((++parseChunks & 1) == 0) { pumpAudio(); vTaskDelay(1); }
            size_t n = file.read(ioBuf, kChunkSz);
            if (n == 0) break;
            for (size_t i = 0; i < n; i++) {
                char c = static_cast<char>(ioBuf[i]);
                if (inStr) {
                    if (esc) {
                        if (fLen + 1 < kFieldSz) fieldBuf[fLen++] = c;
                        esc = false;
                    } else if (c == '\\') {
                        esc = true;
                    } else if (c == '\"') {
                        fieldBuf[fLen] = '\0';
                        inStr = false;
                        if (item == 0) {
                            char favChar = (fieldBuf[0] == '\0') ? '*' : fieldBuf[0];
                            target.fav.push_back(favChar);
                            staCnt++;
                            if (favChar == '*') {
                                favCnt++;
                                target.favStaNr.push_back(staCnt);
                            }
                        } else if (item == 1) {
                            target.country.push_back(fieldBuf);
                        } else if (item == 2) {
                            target.name.push_back(fieldBuf);
                        } else if (item == 3) {
                            target.url.push_back(fieldBuf);
                            if ((staCnt & 0xFF) == 0) { pumpAudio(); vTaskDelay(1); }
                        }
                        item++;
                        if (item > 3) {
                            item = 0;
                            if (staCnt >= MAX_STATIONS) break;
                        }
                    } else {
                        if (fLen + 1 < kFieldSz) fieldBuf[fLen++] = c;
                    }
                } else if (c == '\"') {
                    inStr = true;
                    esc   = false;
                    fLen  = 0;
                }
            }
        }

        // Guard against a truncated final record
        while (target.country.size() <= staCnt) target.country.push_back("unknown");
        while (target.name.size() <= staCnt)    target.name.push_back("unknown");
        while (target.url.size() <= staCnt)     target.url.push_back("unknown");

        free(fieldBuf);
        free(ioBuf);
        file.close();
        return staCnt > 0;
    }

  public:
    void scanStationGroups() {
        m_groups.clear();
        clearSearchIndex();
        m_searchEntries.reserve(32768);
        m_browseFile.reset();
        m_browseCnt = 0;

        constexpr size_t kScanBufSz = 4096;
        uint8_t* scanBuf = static_cast<uint8_t*>(ps_malloc(kScanBufSz));
        if (!scanBuf) scanBuf = static_cast<uint8_t*>(malloc(kScanBufSz));

        if (SD_MMC.exists("/Stations")) {
            File dir = SD_MMC.open("/Stations");
            if (dir && dir.isDirectory()) {
                uint16_t scanned = 0;
                while (true) {
                    File entry = dir.openNextFile();
                    if (!entry) break;
                    if (!entry.isDirectory()) {
                        ps_ptr<char> fname = entry.name();
                        int32_t      sl = fname.last_index_of('/');
                        if (sl >= 0) fname = fname.substr(sl + 1);
                        if (!fname.starts_with(".") && (fname.ends_with(".json") || fname.ends_with(".JSON"))) {
                            if (strncasecmp(fname.c_get(), "INDIA_", 6) == 0) {
                                entry.close();
                                continue;
                            }
                            ps_ptr<char> fpath;
                            fpath.assignf("/Stations/{}", fname);
                            entry.close();
                            StationGroup grp;
                            grp.displayName = formatGroupName(fname);
                            grp.filePath = fpath;
                            grp.count = indexAndCountStationsInFile(fpath.c_get(), grp.indexStart, grp.indexCount, scanBuf, kScanBufSz);
                            extern Audio audio;
                            if (audio.isRunning()) {
                                for (uint8_t k = 0; k < 8; k++) audio.loop();
                            }
                            if (grp.count > 0) { m_groups.push_back(grp); }
                            if ((++scanned & 7) == 0) vTaskDelay(1);
                            continue;
                        }
                    }
                    entry.close();
                }
            }
            if (dir) dir.close();
        }
        if (scanBuf) free(scanBuf);

        // Priority order: 0 = AIR (primary default), 1 = India (favorite country), 2 = All others A-Z
        auto getPriority = [](const StationGroup& g) -> int {
            const char* n = g.displayName.c_get();
            if (!n) return 2;
            if (strcasecmp(n, "AIR") == 0) return 0;
            if (strncasecmp(n, "India", 5) == 0) return 1;
            return 2;
        };

        std::sort(m_groups.begin(), m_groups.end(), [&](const StationGroup& a, const StationGroup& b) {
            int pa = getPriority(a);
            int pb = getPriority(b);
            if (pa != pb) return pa < pb;
            const char* sa = a.displayName.c_get();
            const char* sb = b.displayName.c_get();
            while (*sa && *sb) {
                int ca = tolower((unsigned char)*sa);
                int cb = tolower((unsigned char)*sb);
                if (ca != cb) return ca < cb;
                sa++;
                sb++;
            }
            return tolower((unsigned char)*sa) < tolower((unsigned char)*sb);
        });

        // Fallback to legacy /stations.json if /Stations/ is missing or empty
        if (m_groups.empty() && SD_MMC.exists("/stations.json")) {
            StationGroup grp;
            grp.displayName = "All Stations";
            grp.filePath = "/stations.json";
            grp.count = indexAndCountStationsInFile("/stations.json", grp.indexStart, grp.indexCount);
            m_groups.push_back(grp);
        }
    }

    bool hasSearchIndex() const { return !m_searchEntries.empty() && m_searchText != nullptr; }

    template <typename HitFn>
    size_t searchInRam(
        const char* query, size_t maxHits, HitFn&& onHit) const {
        if (!query || !hasSearchIndex() || maxHits == 0) return 0;
        char lowQ[64];
        size_t qLen = 0;
        const char* p = query;
        while (*p == ' ' || *p == '\t') p++;
        while (*p && qLen + 1 < sizeof(lowQ)) {
            lowQ[qLen++] = static_cast<char>(
                tolower(static_cast<unsigned char>(*p++)));
        }
        while (qLen > 0 &&
               (lowQ[qLen - 1] == ' ' || lowQ[qLen - 1] == '\t')) {
            qLen--;
        }
        lowQ[qLen] = '\0';
        if (qLen == 0) return 0;

        const char* toks[6];
        size_t      tokLen[6];
        size_t      tokCnt = 0;
        char* tp = lowQ;
        while (*tp && tokCnt < 6) {
            while (*tp == ' ' || *tp == '\t') tp++;
            if (!*tp) break;
            toks[tokCnt] = tp;
            while (*tp && *tp != ' ' && *tp != '\t') tp++;
            tokLen[tokCnt] = static_cast<size_t>(tp - toks[tokCnt]);
            if (*tp) *tp++ = '\0';
            tokCnt++;
        }
        if (tokCnt == 0) return 0;

        auto wordPrefix = [](const char* hay, const char* lowN,
                             size_t nLen) -> bool {
            if (!hay || !lowN || nLen == 0) return false;
            size_t hLen = strlen(hay);
            if (nLen > hLen) return false;
            for (size_t i = 0; i <= hLen - nLen; i++) {
                if (i > 0 && hay[i - 1] != ' ' &&
                    hay[i - 1] != '_' && hay[i - 1] != '-') {
                    continue;
                }
                size_t j = 0;
                while (j < nLen &&
                       static_cast<char>(tolower(
                           static_cast<unsigned char>(hay[i + j])))
                       == lowN[j]) {
                    j++;
                }
                if (j == nLen) return true;
            }
            return false;
        };

        auto matchAllName = [&](const char* sName,
                                size_t sLen) -> bool {
            for (size_t k = 0; k < tokCnt; k++) {
                if (!containsICaseFast(sName, sLen,
                                       toks[k], tokLen[k])) {
                    return false;
                }
            }
            return true;
        };

        size_t hits = 0;
        size_t entryCnt = m_searchEntries.size();

        // Pass 1: All tokens match station name
        for (size_t g = 0; g < m_groups.size() && hits < maxHits; g++) {
            const auto& grp = m_groups[g];
            const char* gName = grp.displayName.c_get();
            const char* gPath = grp.filePath.c_get();
            uint32_t endIdx = std::min<uint32_t>(
                grp.indexStart + grp.indexCount,
                static_cast<uint32_t>(entryCnt));
            for (uint32_t i = grp.indexStart;
                 i < endIdx && hits < maxHits; i++) {
                const auto& se = m_searchEntries[i];
                const char* sName = m_searchText + se.nameOff;
                if (matchAllName(sName, se.nameLen)) {
                    onHit(gName ? gName : "", gPath ? gPath : "",
                          se.staNr, sName, se.cc);
                    hits++;
                }
            }
        }

        // Pass 2: Multi-word combined (station name + country/group)
        if (tokCnt >= 2 && hits < maxHits) {
            for (size_t g = 0;
                 g < m_groups.size() && hits < maxHits; g++) {
                const auto& grp = m_groups[g];
                const char* gName = grp.displayName.c_get();
                const char* gPath = grp.filePath.c_get();
                const char* gLbl =
                    (gName && strcasecmp(gName, "AIR") == 0)
                    ? "AIR AKASHVANI" : (gName ? gName : "");
                uint32_t endIdx = std::min<uint32_t>(
                    grp.indexStart + grp.indexCount,
                    static_cast<uint32_t>(entryCnt));
                for (uint32_t i = grp.indexStart;
                     i < endIdx && hits < maxHits; i++) {
                    const auto& se = m_searchEntries[i];
                    const char* sName = m_searchText + se.nameOff;
                    if (matchAllName(sName, se.nameLen)) continue;
                    bool ok = true;
                    for (size_t k = 0; k < tokCnt; k++) {
                        bool inN = containsICaseFast(
                            sName, se.nameLen, toks[k], tokLen[k]);
                        bool inG = (tokLen[k] == 2)
                            ? (gName && strcasecmp(gName, toks[k]) == 0)
                            : wordPrefix(gLbl, toks[k], tokLen[k]);
                        bool inC = (tokLen[k] == 2 &&
                            strcasecmp(se.cc, toks[k]) == 0);
                        if (!inN && !inG && !inC) {
                            ok = false;
                            break;
                        }
                    }
                    if (ok) {
                        onHit(gName ? gName : "", gPath ? gPath : "",
                              se.staNr, sName, se.cc);
                        hits++;
                    }
                }
            }
        }

        // Pass 3: Single-word country/group word-prefix match
        if (tokCnt == 1 && tokLen[0] >= 2 && hits < maxHits) {
            for (size_t g = 0;
                 g < m_groups.size() && hits < maxHits; g++) {
                const auto& grp = m_groups[g];
                const char* gName = grp.displayName.c_get();
                const char* gPath = grp.filePath.c_get();
                const char* gLbl =
                    (gName && strcasecmp(gName, "AIR") == 0)
                    ? "AIR AKASHVANI" : (gName ? gName : "");
                bool gOk = (tokLen[0] == 2)
                    ? (gName && strcasecmp(gName, toks[0]) == 0)
                    : wordPrefix(gLbl, toks[0], tokLen[0]);
                if (!gOk) continue;
                uint32_t endIdx = std::min<uint32_t>(
                    grp.indexStart + grp.indexCount,
                    static_cast<uint32_t>(entryCnt));
                for (uint32_t i = grp.indexStart;
                     i < endIdx && hits < maxHits; i++) {
                    const auto& se = m_searchEntries[i];
                    const char* sName = m_searchText + se.nameOff;
                    if (matchAllName(sName, se.nameLen)) continue;
                    onHit(gName ? gName : "", gPath ? gPath : "",
                          se.staNr, sName, se.cc);
                    hits++;
                }
            }
        }
        return hits;
    }

    uint16_t     getGroupCount() { return m_groups.size(); }
    ps_ptr<char> getGroupName(uint16_t idx) { return (idx < m_groups.size()) ? m_groups[idx].displayName : ps_ptr<char>(""); }
    ps_ptr<char> getGroupFilePath(uint16_t idx) { return (idx < m_groups.size()) ? m_groups[idx].filePath : ps_ptr<char>("/stations.json"); }
    uint16_t     getGroupStationCount(uint16_t idx) { return (idx < m_groups.size()) ? m_groups[idx].count : 0; }
    ps_ptr<char> getActiveFilePath() { return m_activeFile; }

    int16_t getActiveGroupIndex() {
        for (size_t i = 0; i < m_groups.size(); i++) {
            if (m_groups[i].filePath.equals(m_activeFile)) return (int16_t)i;
        }
        return -1;
    }

    bool loadStationFile(ps_ptr<char> filePath,
                         bool forceReload = false) {
        if (!filePath.valid() ||
            !SD_MMC.exists(filePath.c_get())) return false;
        if (!forceReload && m_activeFile.valid() &&
            m_activeFile.equals(filePath) && m_staCnt > 0) {
            return true;
        }
        if (parseJsonToStationList(filePath.c_get(), m_stations, m_staCnt, m_staFavCnt)) {
            m_activeFile = filePath;
            return true;
        }
        return false;
    }

    bool loadBrowseGroup(uint16_t groupIdx) {
        if (groupIdx >= m_groups.size()) return false;
        const ps_ptr<char>& targetFile = m_groups[groupIdx].filePath;
        m_browseGroupName = m_groups[groupIdx].displayName;
        if (m_browseFile.valid() && m_browseFile.equals(targetFile) && m_browseCnt > 0) return true;
        m_browseFile = targetFile;
        if (m_activeFile.valid() && m_activeFile.equals(targetFile) && m_staCnt > 0) {
            m_browse       = m_stations;
            m_browseCnt    = m_staCnt;
            m_browseFavCnt = m_staFavCnt;
            return true;
        }
        return parseJsonToStationList(m_browseFile.c_get(), m_browse, m_browseCnt, m_browseFavCnt);
    }

    uint16_t     getBrowseCount() { return m_browseCnt; }
    ps_ptr<char> getBrowseGroupName() { return m_browseGroupName; }
    ps_ptr<char> getBrowseFilePath() { return m_browseFile; }

    ps_ptr<char> getBrowseStationName(uint16_t staNr) {
        if (staNr < 1 || staNr > m_browseCnt) return {};
        return m_browse.name[staNr];
    }

    char getBrowseStationFav(uint16_t staNr) {
        if (staNr < 1 || staNr > m_browseCnt) return '0';
        return m_browse.fav[staNr];
    }

    bool commitBrowseGroup() {
        if (m_browseFile.equals(m_activeFile) && m_staCnt > 0) return true;
        if (m_browseCnt > 0 && m_browseFile.valid()) {
            m_stations   = m_browse;
            m_staCnt     = m_browseCnt;
            m_staFavCnt  = m_browseFavCnt;
            m_activeFile = m_browseFile;
            return true;
        }
        return loadStationFile(m_browseFile);
    }

    void updateStationsList() {
        scanStationGroups();
        if (!loadStationFile(m_activeFile, true)) {
            if (!m_groups.empty()) {
                loadStationFile(m_groups[0].filePath);
            } else {
                loadStationFile("/stations.json");
            }
        }
    }
    //----------------------------------------------------------------------------------------------------------
    uint16_t getCurrentStationNumber() { return *m_curStation; }
    //----------------------------------------------------------------------------------------------------------
    uint16_t getSumStations() { return m_staCnt; }
    //----------------------------------------------------------------------------------------------------------
    uint16_t getSumFavStations() { return m_staFavCnt; }
    //----------------------------------------------------------------------------------------------------------
    uint16_t nextStation() {
        if (!m_staCnt) return 1;
        (*m_curStation)++;
        if (*m_curStation > m_staCnt) *m_curStation = 1;
        return *m_curStation;
    }
    //----------------------------------------------------------------------------------------------------------
    uint16_t nextFavStation() {
        if (!m_staCnt) return 1;
        uint16_t cnt = 0;
        int32_t  tmp = (*m_curStation);
        while (true) {
            tmp++;
            cnt++;
            if (cnt > m_staCnt) break;
            if (tmp > m_staCnt) tmp = 1;
            if (m_stations.fav[tmp] == '*') {
                *m_curStation = tmp;
                break;
            }
        }
        return *m_curStation;
    }
    //----------------------------------------------------------------------------------------------------------
    uint16_t prevStation() {
        if (!m_staCnt) return 1;
        (*m_curStation)--;
        if (*m_curStation < 1) *m_curStation = m_staCnt;
        return *m_curStation;
    }
    //----------------------------------------------------------------------------------------------------------
    uint16_t prevFavStation() {
        if (!m_staCnt) return 1;
        uint16_t cnt = 0;
        int32_t  tmp = (*m_curStation); 
        while (true) {
            tmp--;
            cnt++;
            if (cnt > m_staCnt) break;
            if (tmp < 1) tmp = m_staCnt;
            if (m_stations.fav[tmp] == '*') {
                *m_curStation = tmp;
                break;
            }
        }
        return *m_curStation;
    }
    //----------------------------------------------------------------------------------------------------------
    uint16_t setStationByNumber(uint16_t staNr) {
        if (!m_staCnt) return 1;
        if (staNr > m_staCnt)
            *m_curStation = m_staCnt;
        else if (staNr == 0) {
            *m_curStation = 1;
        } else {
            *m_curStation = staNr;
        }
        return *m_curStation;
    }
    //----------------------------------------------------------------------------------------------------------
    ps_ptr<char> getStationName(uint16_t staNr) {
        if (staNr > m_staCnt) return {};
        if (!m_stations.name[staNr]) return {};
        return m_stations.name[staNr];
    }
    char getStationFav(uint16_t staNr) {
        if (staNr > m_staCnt) return '0';
        if (!m_stations.fav[staNr]) return '0';
        return m_stations.fav[staNr];
    }
    ps_ptr<char> getStationUrl(uint16_t staNr) {
        if (staNr > m_staCnt) return "unknown";
        if (!m_stations.url[staNr]) return "unknown";
        return m_stations.url[staNr];
    }
    ps_ptr<char> getStationCountry(uint16_t staNr) {
        if (staNr > m_staCnt) return "unknown";
        if (!m_stations.country[staNr].valid()) return "unknown";
        return m_stations.country[staNr];
    } 

    bool updateStationUrl(uint16_t staNr, ps_ptr<char> newUrl, bool persistToSd = true) {
        if (staNr < 1 || staNr > m_staCnt || !newUrl.valid() || newUrl.strlen() < 10) return false;
        if (m_stations.url[staNr].valid() && m_stations.url[staNr].equals(newUrl)) return true;

        m_stations.url[staNr] = newUrl;
        if (!persistToSd || !m_activeFile.valid() || m_activeFile.strlen() < 6) return true;

        ps_ptr<char> tmpPath = m_activeFile;
        tmpPath.append(".tmp");
        File out = SD_MMC.open(tmpPath.c_get(), "w", true);
        if (!out) return false;

        auto writeSafe = [&](const char* s) {
            if (!s) return;
            char   buf[256];
            size_t len = 0;
            while (*s) {
                char c = *s++;
                if (c == '\"') c = '\'';
                else if (c == '\\' || (uint8_t)c < 0x20) continue;
                buf[len++] = c;
                if (len == sizeof(buf)) { out.write(reinterpret_cast<const uint8_t*>(buf), len); len = 0; }
            }
            if (len > 0) out.write(reinterpret_cast<const uint8_t*>(buf), len);
        };

        out.print("[\n");
        for (uint16_t i = 1; i <= m_staCnt; i++) {
            if (i > 1) out.print(",\n");
            out.print("  [\"");
            if (m_stations.fav[i] == '*') out.print("*");
            out.print("\", \"");
            writeSafe(m_stations.country[i].valid() ? m_stations.country[i].c_get() : "IN");
            out.print("\", \"");
            writeSafe(m_stations.name[i].valid() ? m_stations.name[i].c_get() : "AIR");
            out.print("\", \"");
            writeSafe(m_stations.url[i].valid() ? m_stations.url[i].c_get() : "");
            out.print("\"]");
        }
        out.print("\n]\n");
        out.flush();
        size_t written = out.size();
        out.close();

        if (written < 16) {
            SD_MMC.remove(tmpPath.c_get());
            return false;
        }
        if (SD_MMC.exists(m_activeFile.c_get())) SD_MMC.remove(m_activeFile.c_get());
        if (!SD_MMC.rename(tmpPath.c_get(), m_activeFile.c_get())) return false;

        printfln(s_tag.sd_card, ANSI_ESC_GREEN "Auto-healed station #{} URL in {}", staNr, m_activeFile);
        return true;
    }
};

// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// 📌📌📌   P L A Y L I S T     📌📌📌
// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

class Playlist {

  public:
    Playlist() {}
    ~Playlist() {}

  private:
    ps_ptr<char>        m_playlist_path = {};
    deque<ps_ptr<char>> m_content_file = {};
    deque<ps_ptr<char>> m_content_items = {};
    File                m_playlist_file;
    int16_t             m_index = -1;

    void reset() {
        m_playlist_path.clear();
        m_content_file.clear();
        m_content_items.clear();
        m_playlist_file.close();
        m_index = -1;
    }

    boolean isAudio(ps_ptr<char> file) {
        if (file.ends_with(".mp3") ||  //
            file.ends_with(".aac") ||  //
            file.ends_with(".m4a") ||  //
            file.ends_with(".wav") ||  //
            file.ends_with(".flac") || //
            file.ends_with(".opus") || //
            file.ends_with(".ogg")) {  //
            return true;
        }
        return false;
    }

  public:
    bool create_playlist_from_file(ps_ptr<char> path) {
        reset();

        if (!path.valid()) return false;

        if (!path.ends_with(".m3u")) {
            MWR_LOG_ERROR("wrong playlist path {}", path);
            return false;
        }

        if (!SD_MMC.exists(path.get())) {
            MWR_LOG_ERROR("Playlistfile {} not found", path);
            return false;
        }

        m_playlist_file = SD_MMC.open(path.get());

        if (m_playlist_file.size() > 1048576) {
            MWR_LOG_ERROR("Playlist too big, size is {}", m_playlist_file.size());
            reset();
            return false;
        }

        int idx = path.last_index_of('/');
        if (idx != 0) {
            m_playlist_path = path.substr(0, idx + 1);
        } else {
            m_playlist_path = path;
        }
        ps_ptr<char> readBuff;
        ps_ptr<char> itemName;
        ps_ptr<char> itemPath;

        readBuff.alloc(2024);
        itemName.alloc(2024);
        itemPath.alloc(2024);

        bool hasExtInfo = false;

        while (m_playlist_file.available()) {

            size_t bytesRead = m_playlist_file.readBytesUntil('\n', readBuff.get(), readBuff.size() - 1);

            if (bytesRead < 1) continue;

            readBuff[bytesRead] = '\0';
            readBuff.trim();

            if (readBuff.empty()) continue;                // blank line
            if (readBuff.starts_with("#EXTM3U")) continue; // #EXTM3U

            // #EXTINF
            if (readBuff.starts_with("#EXTINF:")) {
                itemName = readBuff.substr(8);
                int comma = itemName.index_of(',');
                if (comma >= 0) {
                    auto duration = itemName.substr(0, comma);
                    int  d = duration.to_int32();
                    itemName = itemName.substr(comma + 1);                                               // title after the comma
                    if (d > 0) { itemName.appendf(" " ANSI_ESC_YELLOW "{}s" ANSI_ESC_RESET, duration); } // Optionally append duration
                }
                hasExtInfo = true;
                continue;
            }

            // Ignore other comments
            if (readBuff.starts_with("#")) continue;

            // -----------------------------------------
            // Here’s a proper playlist entry
            // -----------------------------------------

            if (readBuff.starts_with("file://")) {
                itemPath = readBuff.substr(7);
                itemPath.urldecode();
            } else if (readBuff.starts_with_icase("http://") || readBuff.starts_with_icase("https://")) {
                itemPath = readBuff;
            } else {
                if (!readBuff.starts_with("/")) {
                    itemPath = m_playlist_path + readBuff;
                } else {
                    itemPath = readBuff;
                }
                itemPath.urldecode();
            }

            // Import audio files only
            if (!isAudio(itemPath)) continue;

            // No EXTINF available:
            // Use the file name as the title
            if (!hasExtInfo) {
                int slash = itemPath.last_index_of('/');
                if (slash >= 0) {
                    itemName = itemPath.substr(slash + 1);
                } else {
                    itemName = itemPath;
                }
            }
            m_content_items.push_back(itemName);
            m_content_file.push_back(itemPath);

            // EXTINF applies only to the next entry exactly
            hasExtInfo = false;
            itemName.clear();
            itemPath.clear();
        }
        m_playlist_file.close();
        return true;
    }

    bool create_playlist_from_SD_folder(ps_ptr<char> path) { // all files within a SD folder
        reset();
        if (!SD_MMC.exists(path.get())) {
            MWR_LOG_ERROR("SD_MMC/{} not exist", path);
            return false;
        }
        File folder = SD_MMC.open(path.get());
        if (!folder.isDirectory()) {
            MWR_LOG_ERROR("SD_MMC{} is not a directory", path);
            folder.close();
            return false;
        }
        m_content_file.clear();  // clear path first
        m_content_items.clear(); // clear name first

        while (true) { // get content
            File file = folder.openNextFile();
            if (!file) break;
            if (file.isDirectory()) { file.close(); continue; }
            if (isAudio(file.name())) {
                m_content_file.push_back(file.path());
                ps_ptr<char> name;
                name = file.name();
                name.appendf("" ANSI_ESC_YELLOW " {}" ANSI_ESC_RESET "", file.size());
                m_content_items.push_back(name);
            }
            file.close();
        }
        folder.close();

        // for (int i = 0; i < m_content_file.size(); i++) {
        //     MWR_LOG_WARN("{}, {}", i, m_content_file[i]);  // path
        //     MWR_LOG_INFO("{}, {}", i, m_content_items[i]); // name
        // }
        return true;
    }

    bool create_playlist_from_DLNA_folder(const std::deque<DLNA_Client::srvItem>* foldercontent) {
        reset();
        for (int i = 0; i < foldercontent->size(); i++) {
            MWR_LOG_DEBUG("{} : ({}) {} {} {}", i, foldercontent->at(i).isAudio, foldercontent->at(i).itemURL, foldercontent->at(i).title, foldercontent->at(i).duration);
            if (!foldercontent->at(i).isAudio) continue;
            uint16_t     itemURL_len = foldercontent->at(i).itemURL.strlen();
            uint16_t     title_len = foldercontent->at(i).title.strlen();
            uint16_t     duration_len = foldercontent->at(i).duration.strlen();
            uint16_t     len = itemURL_len + title_len + duration_len + 3;
            ps_ptr<char> itstr(len);
            itstr = foldercontent->at(i).itemURL;
            itstr += "\n";
            itstr += foldercontent->at(i).duration;
            itstr += ",";
            itstr += foldercontent->at(i).title;
            MWR_LOG_DEBUG("pushing to playlist : {}", itstr);
            m_content_file.push_back(itstr);
            m_content_items.push_back(foldercontent->at(i).title);
        }
        if (!m_content_file.size()) return false;
        MWR_LOG_INFO("pls length {}", m_content_file.size());
        return true;
    }

    void sort_alphabetical() {
        for (size_t i = 0; i < m_content_file.size(); i++) {
            for (size_t j = 1; j < m_content_file.size() - i; j++) {
                if (m_content_file[j - 1] > m_content_file[j]) {
                    swap(m_content_file[j - 1], m_content_file[j]);
                    swap(m_content_items[j - 1], m_content_items[j]);
                }
            }
        }
    }

    void sort_random() {
        if (m_content_file.size() < 2) return;

        for (size_t i = 0; i < m_content_file.size(); i++) {
            size_t randIndex = random(0, m_content_file.size());

            m_content_file[i].swap(m_content_file[randIndex]);
            m_content_items[i].swap(m_content_items[randIndex]);
        }
    }

    int16_t next_index() {
        if ((m_index + 1) == m_content_file.size()) return -1;
        m_index++;
        return m_index;
    }

    int16_t previous_index() {
        if (m_index == -1) return -1;
        m_index--;
        return m_index;
    }

    ps_ptr<char> get_file_by_index(uint16_t idx) {
        ps_ptr<char> s = "";
        if (idx < m_content_file.size()) s = m_content_file[idx];
        return s;
    }

    ps_ptr<char> get_items_by_index(uint16_t idx) {
        ps_ptr<char> s = "";
        if (idx < m_content_items.size()) s = m_content_items[idx];
        return s;
    }

    ps_ptr<char> get_file() {
        ps_ptr<char> s = "";
        if (m_index == -1) { return s; }
        if (m_index >= m_content_file.size()) { return s; }
        s = m_content_file[m_index];
        return s;
    }

    ps_ptr<char> get_items() {
        ps_ptr<char> s = "";
        if (m_index == -1) { return s; }
        if (m_index >= m_content_items.size()) { return s; }
        s = m_content_items[m_index];
        return s;
    }

    ps_ptr<char> get_coloured_file() {
        ps_ptr<char> s = "";
        if (m_index != -1) s.assignf(ANSI_ESC_CYAN "{}" ANSI_ESC_RESET, m_content_file[m_index]);
        s.println();
        return s;
    }

    ps_ptr<char> get_coloured_index() {
        ps_ptr<char> s = "";
        if (m_index != -1) s.assignf(ANSI_ESC_ORANGE "{:03}/{:03}" ANSI_ESC_RESET, m_index + 1, m_content_file.size());
        return s;
    }

    uint16_t get_size() { return m_content_file.size(); }
};

// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// 📌📌📌   R E C O R D E R     📌📌📌
// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

struct WAVHeader {
    char     riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t size;
    char     wave[4] = {'W', 'A', 'V', 'E'};
    char     fmt[4] = {'f', 'm', 't', ' '};
    uint32_t fmtSize = 16;
    uint16_t format = 1;
    uint16_t channels = 2;
    uint32_t sampleRate;
    uint32_t byteRate;
    uint16_t blockAlign;
    uint16_t bits;
    char     data[4] = {'d', 'a', 't', 'a'};
    uint32_t dataSize;
};

constexpr size_t REC_BUFFER_SIZE   = 1024 * 1024; // 1 MB PSRAM (~5.9 s at 44.1 kHz stereo 16-bit)
constexpr size_t REC_BUFFER_MASK   = REC_BUFFER_SIZE - 1;
constexpr size_t WRITE_CHUNK_SIZE  = 16384;       // 16 KB internal-DMA aligned SD burst writes
constexpr size_t SD_FLUSH_INTERVAL = 4194304;     // Flush FAT metadata every 4 MB (~23.7 s)
ps_ptr<uint8_t>  rec_buffer;
ps_ptr<uint8_t>  writeBuffer;

class AudioRecorder {
  public:
    std::atomic<size_t> writePos{0};
    std::atomic<size_t> readPos{0};
    uint32_t            totalBytes = 0;
    uint32_t            sampleRate = 44100;
    uint32_t            overflowCount = 0;
    uint32_t            maxWriteMs = 0;
    uint32_t            startMs = 0;
    char                currentFile[96] = {0};

    volatile bool startRequested = false;
    volatile bool stopRequested  = false;
    volatile bool capturing      = false;
    volatile bool running        = false;

    bool push16(const int32_t* data, size_t samples) {
        size_t bytes16 = samples * sizeof(int16_t);

        size_t currentWrite = writePos.load(std::memory_order_relaxed);
        size_t currentRead  = readPos.load(std::memory_order_acquire);

        size_t free = (currentRead + REC_BUFFER_SIZE - currentWrite - 1) & REC_BUFFER_MASK;

        if (bytes16 > free) {
            overflowCount++;
            return false;
        }

        uint8_t* buf = rec_buffer.get();
        if (!buf) return false;
        size_t firstSamples = std::min(samples, (REC_BUFFER_SIZE - currentWrite) >> 1);
        int16_t* dst1 = reinterpret_cast<int16_t*>(buf + currentWrite);
        for (size_t i = 0; i < firstSamples; i++) {
            int32_t v = data[i] >> 16;
            if (v > 32767) v = 32767;
            else if (v < -32768) v = -32768;
            dst1[i] = static_cast<int16_t>(v);
        }
        if (samples > firstSamples) {
            int16_t* dst2 = reinterpret_cast<int16_t*>(buf);
            for (size_t i = firstSamples; i < samples; i++) {
                int32_t v = data[i] >> 16;
                if (v > 32767) v = 32767;
                else if (v < -32768) v = -32768;
                dst2[i - firstSamples] = static_cast<int16_t>(v);
            }
        }
        currentWrite = (currentWrite + bytes16) & REC_BUFFER_MASK;

        writePos.store(currentWrite, std::memory_order_release);
        return true;
    }

    size_t pop(uint8_t* dest, size_t maxLen) {
        size_t currentRead  = readPos.load(std::memory_order_relaxed);
        size_t currentWrite = writePos.load(std::memory_order_acquire);

        if (currentRead == currentWrite) return 0;

        size_t avail = (currentWrite >= currentRead) ? (currentWrite - currentRead)
                                                     : (REC_BUFFER_SIZE - currentRead + currentWrite);
        size_t toRead     = std::min(avail, maxLen);
        size_t firstChunk = std::min(toRead, REC_BUFFER_SIZE - currentRead);
        memcpy(dest, &rec_buffer[currentRead], firstChunk);
        if (toRead > firstChunk) {
            memcpy(dest + firstChunk, &rec_buffer[0], toRead - firstChunk);
        }

        readPos.store((currentRead + toRead) & REC_BUFFER_MASK, std::memory_order_release);
        return toRead;
    }

    size_t available() {
        size_t w = writePos.load(std::memory_order_acquire);
        size_t r = readPos.load(std::memory_order_acquire);
        return (w >= r) ? (w - r) : (REC_BUFFER_SIZE - r + w);
    }
};

volatile bool s_f_searchActive = false;
AudioRecorder recorder;

void wavWriterTask(void*) {
    File      file;
    WAVHeader hdr;
    bool      fileOpen = false;

    size_t   writeBufferFill = 0;
    uint8_t* dmaBuf = static_cast<uint8_t*>(heap_caps_malloc(
        WRITE_CHUNK_SIZE,
        MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
    uint8_t* wBuf = dmaBuf ? dmaBuf : writeBuffer.get();
    uint32_t bytesSinceFlush = 0;

    while (true) {
        // --- START REQUEST ---
        if (recorder.startRequested && !fileOpen) {
            recorder.startRequested = false;
            recorder.stopRequested  = false;

            if (!SD_MMC.exists("/Media")) SD_MMC.mkdir("/Media");
            if (!SD_MMC.exists("/Media/Recordings")) SD_MMC.mkdir("/Media/Recordings");

            time_t    now = time(nullptr);
            struct tm ti {};
            if (now > 1700000000 && localtime_r(&now, &ti)) {
                snprintf(recorder.currentFile, sizeof(recorder.currentFile),
                         "/Media/Recordings/REC_%04d%02d%02d_%02d%02d%02d.wav",
                         ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday,
                         ti.tm_hour, ti.tm_min, ti.tm_sec);
            } else {
                snprintf(recorder.currentFile, sizeof(recorder.currentFile),
                         "/Media/Recordings/REC_%lu.wav", (unsigned long)(millis() / 1000UL));
            }

            file = SD_MMC.open(recorder.currentFile, FILE_WRITE);
            if (!file) {
                MWR_LOG_ERROR("Failed to open file! \"{}\"", recorder.currentFile);
                s_f_recording      = false;
                recorder.capturing = false;
                recorder.running   = false;
                continue;
            }

            hdr.sampleRate = recorder.sampleRate;
            hdr.byteRate   = recorder.sampleRate * 2 * 2;
            hdr.blockAlign = 2 * 2;
            hdr.bits       = 16;
            hdr.dataSize   = 0;
            hdr.size       = 36;

            file.write((uint8_t*)&hdr, sizeof(hdr));
            recorder.writePos.store(0, std::memory_order_release);
            recorder.readPos.store(0, std::memory_order_release);
            recorder.overflowCount = 0;
            recorder.maxWriteMs    = 0;
            recorder.totalBytes    = 0;
            recorder.startMs       = millis();
            writeBufferFill        = 0;
            bytesSinceFlush        = 0;
            fileOpen               = true;
            writeBuffer.clear();
            recorder.running   = true;
            recorder.capturing = true;
            printfln(s_tag.recorder, ANSI_ESC_YELLOW "Recording started: {}", recorder.currentFile);
        }

        // --- WRITE DATA ---
        if (fileOpen && (!s_f_searchActive || recorder.available() > (REC_BUFFER_SIZE * 3) / 4)) {
            uint8_t chunksWritten = 0;
            uint8_t maxChunks = 2;
            while (chunksWritten < maxChunks) {
                while (writeBufferFill < WRITE_CHUNK_SIZE) {
                    size_t spaceInLocalBuffer = WRITE_CHUNK_SIZE - writeBufferFill;
                    size_t bytesRead          = recorder.pop(wBuf + writeBufferFill, spaceInLocalBuffer);
                    if (bytesRead == 0) break;
                    writeBufferFill += bytesRead;
                }

                if (writeBufferFill < WRITE_CHUNK_SIZE) break;

                uint32_t t0      = millis();
                size_t   written = file.write(wBuf, WRITE_CHUNK_SIZE);
                uint32_t dt      = millis() - t0;
                if (dt > recorder.maxWriteMs) recorder.maxWriteMs = dt;

                static uint8_t sdErrStreak = 0;
                if (written != WRITE_CHUNK_SIZE) {
                    MWR_LOG_ERROR("SD write error ({}/{})!", (unsigned)written, (unsigned)WRITE_CHUNK_SIZE);
                    if (++sdErrStreak >= 3) {
                        s_f_recording          = false;
                        recorder.stopRequested = true;
                        sdErrStreak            = 0;
                        break;
                    }
                } else {
                    sdErrStreak = 0;
                }

                recorder.totalBytes += written;
                bytesSinceFlush     += written;
                writeBufferFill      = 0;
                chunksWritten++;

                if (bytesSinceFlush >= SD_FLUSH_INTERVAL) {
                    uint32_t tf = millis();
                    file.flush();
                    uint32_t df = millis() - tf;
                    if (df > recorder.maxWriteMs) recorder.maxWriteMs = df;
                    bytesSinceFlush = 0;
                }

                // Yield between 16 KB DMA bursts
                vTaskDelay(pdMS_TO_TICKS(2));
            }
        }

        // --- STOP REQUEST ---
        if (recorder.stopRequested && fileOpen) {
            recorder.stopRequested = false;
            recorder.capturing     = false;

            // Drain remaining PCM sitting in rec_buffer before finalizing WAV header
            size_t drainedBudget = REC_BUFFER_SIZE;
            while (drainedBudget > 0) {
                size_t space = WRITE_CHUNK_SIZE - writeBufferFill;
                size_t got   = (space > 0) ? recorder.pop(wBuf + writeBufferFill, space) : 0;
                writeBufferFill += got;
                if (writeBufferFill == WRITE_CHUNK_SIZE) {
                    size_t w = file.write(wBuf, WRITE_CHUNK_SIZE);
                    recorder.totalBytes += w;
                    drainedBudget = (drainedBudget > WRITE_CHUNK_SIZE) ? (drainedBudget - WRITE_CHUNK_SIZE) : 0;
                    writeBufferFill = 0;
                    vTaskDelay(1);
                } else if (got == 0) {
                    break;
                }
            }
            if (writeBufferFill > 0) {
                size_t w = file.write(wBuf, writeBufferFill);
                recorder.totalBytes += w;
                writeBufferFill = 0;
            }

            hdr.dataSize = recorder.totalBytes;
            hdr.size     = recorder.totalBytes + 36;

            file.seek(0);
            file.write((uint8_t*)&hdr, sizeof(hdr));
            file.flush();
            file.close();

            fileOpen         = false;
            recorder.running = false;
            printfln(s_tag.recorder,
                     "Recording stopped. Total bytes: " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET
                     ", Overflows: " ANSI_ESC_CYAN "{}" ANSI_ESC_RESET
                     ", Max SD write: " ANSI_ESC_CYAN "{} ms",
                     recorder.totalBytes, recorder.overflowCount, recorder.maxWriteMs);
        }

        vTaskDelay(pdMS_TO_TICKS(fileOpen ? 2 : 10));
    }
}

void audio_process_raw_samples(int32_t* outBuff, int16_t validSamples) {
    if (recorder.capturing && validSamples > 0) { recorder.push16(outBuff, (size_t)validSamples); }
}

// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
const char ir_symbols[34][15] = {"ZERO",        "ONE",        "TWO",        "THREE",     "FOUR",    "FIFE",    "SIX",  "SEVEN",        "EIGHT",    "NINE",    "MUTE",
                                 "ARROW_RIGHT", "ARROW_LEFT", "ARROW_DOWN", "ARROW_UP",  "MODE",    "OKAY",    "N/A",  "PAUSE/RESUME", "STOP",     "ON/OFF",  "RADIO",
                                 "PLAYER",      "DLNA",       "CLOCK",      "OFF_TIMER", "VOLUME+", "VOLUME-", "-30s", "+30s",         "CHANNEL+", "CHANNEL-"};
// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————

// —————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
// 📌📌📌  I R _ B U T T O N S  📌📌📌
// —————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
class IR_buttons {
  private:
    settings_s* m_settings;
    uint8_t     m_numOfIrButtons = 0;

  public:
    IR_buttons(settings_s* s) {
        m_settings = s;
        m_numOfIrButtons = 0;
    }
    ~IR_buttons() {}

    const char* skipWhitespace(const char* str) { // Helper function: Skip spaces
        while (*str && isspace(*str)) { str++; }
        return str;
    }

    const char* extractString(const char* ptr, ps_ptr<char>& dest) {
        if (*ptr != '"') {
            Serial.println("Error: Expected string.");
            return nullptr;
        }
        ++ptr;
        const char* start = ptr;
        while (*ptr && *ptr != '"') { ++ptr; }
        if (*ptr != '"') {
            Serial.println("Error: Unterminated string.");
            return nullptr;
        }
        dest.assign(start, ptr - start);
        return ptr + 1;
    }

    bool parseJSONString(ps_ptr<char> jsonString) { // Function to parse the JSON string
        const char*  ptr = jsonString.get();
        uint8_t      buttonNr = 0;
        size_t       buttonIndex = 0;
        ps_ptr<char> v;

        // Check if the JSON string starts with '['
        ptr = skipWhitespace(ptr);
        if (*ptr != '[') {
            Serial.println("Error: Expected '[' to start array.");
            return false;
        }
        ptr++; // Überspringe '['

        // Process each JSON object in the array
        while (*ptr && *ptr != ']' && buttonIndex < 43) {
            ptr = skipWhitespace(ptr);

            if (*ptr != '{') {
                Serial.println("Error: Expected '{' to start an object.");
                return false;
            }

            ptr++; // skip '{'

            int16_t      val = -1;
            ps_ptr<char> label;
            bool         validObject = false;

            while (*ptr && *ptr != '}') {
                ps_ptr<char> value;
                ps_ptr<char> key;

                ptr = skipWhitespace(ptr);

                // Schlüssel extrahieren
                if (*ptr == '\"') {
                    ptr++; // skip '"'
                    const char* keyStart = ptr;
                    while (*ptr && *ptr != '\"') { ptr++; }
                    if (*ptr != '"') {
                        Serial.println("Error: Unterminated key.");
                        return false;
                    }
                    key.assign(keyStart, ptr - keyStart);
                    ptr++; // skip '"'
                    ptr = skipWhitespace(ptr);

                    if (*ptr == ':') {
                        ptr++; // skip ':'
                        ptr = skipWhitespace(ptr);
                        // Value based on key
                        if (key[0] == 'A') { // IR Address
                            buttonNr = 42;
                            ptr = extractString(ptr, value);
                            if (!ptr) return false; // error found
                            val = value.to_int16(); // Hex in uint8_t umwandeln
                            validObject = true;
                        } else if (key[0] == 'C') {
                            ; // IR command unused
                            buttonNr = 43;
                            ptr = extractString(ptr, value);
                            if (!ptr) return false; // error found
                            val = value.to_int16(); // Hex in uint8_t umwandeln
                            validObject = true;
                        } else if (isdigit(key[0])) { // Nummer, z.B. "0", "10"
                            buttonNr = key.to_uint8();
                            ptr = extractString(ptr, value);
                            if (!ptr) return false; // error found
                            val = value.to_int16(); // Hex in uint8_t umwandeln
                            validObject = true;
                        } else if (key == "label") { // Label
                            ptr = extractString(ptr, label);
                            if (!ptr) return false; // error found
                        }
                    }
                }

                ptr = skipWhitespace(ptr);
                if (*ptr == ',') {
                    ptr++; // skip ','
                }
            }

            // Make sure both values are present
            if (validObject && label.valid() && buttonNr < 45) {
                m_settings->irbuttons[buttonNr].val = val;
                m_settings->irbuttons[buttonNr].label = label;
                // MWR_LOG_WARN("buttonNr {}, val {}, label {}", buttonNr, m_settings->irbuttons[buttonNr].val, m_settings->irbuttons[buttonNr].label);
                buttonIndex++;
            } else {
                Serial.println("Error: Invalid object, missing buttonNr or label.");
                return false;
            }

            ptr = skipWhitespace(ptr);
            if (*ptr == '}') {
                ptr++; // skip '}'
            }

            ptr = skipWhitespace(ptr);
            if (*ptr == ',') {
                ptr++; // skip ','
            }
        }

        // Check that the array ends correctly with ']'
        ptr = skipWhitespace(ptr);
        if (*ptr != ']') {
            Serial.println("Error: Expected ']' to close array.");
            return false;
        }
        return true; // JSON parsed successfully
    }

    uint8_t loadButtonsFromJSON(const char* filename) {
        File file = SD_MMC.open(filename);
        if (!file) {
            Serial.println("Failed to open file");
            return 0;
        }
        size_t fsz = file.size();
        ps_ptr<char> jsonString;
        if (fsz == 0 || fsz > 65536 || !jsonString.alloc(fsz + 1)) {
            file.close();
            return 0;
        }
        size_t rd = file.readBytes(jsonString.get(), fsz);
        jsonString[rd] = '\0';
        file.close();
        // JSON parsen
        if (!parseJSONString(jsonString)) {
            Serial.println("Failed to parse JSON.");
            return 0;
        }
        // Anzahl der IR-Buttons ermitteln
        m_numOfIrButtons = 0;
        while (m_numOfIrButtons < 45 && !m_settings->irbuttons[m_numOfIrButtons].label.empty()) { ++m_numOfIrButtons; }
        m_settings->numOfIrButtons = m_numOfIrButtons;
        return m_numOfIrButtons;
    }
};
// ——————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————————
