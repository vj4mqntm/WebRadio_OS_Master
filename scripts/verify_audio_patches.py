import os
import re
import shutil
import stat
import sys
from pathlib import Path

_PIO_ENV = None
if "Import" in globals():
    Import("env")
    _PIO_ENV = env
    PROJECT_DIR = Path(env.subst("$PROJECT_DIR"))
elif "__file__" in globals():
    PROJECT_DIR = Path(__file__).resolve().parent.parent
else:
    PROJECT_DIR = Path.cwd()
AUDIO_CPP   = PROJECT_DIR / "lib" / "ESP32-audioI2S" / "src" / "Audio.cpp"
LIBDEPS_DIR = PROJECT_DIR / ".pio" / "libdeps"


def find_func_span(text: str, sig_regex: str):
    m = re.search(sig_regex, text)
    if not m:
        return None
    i = m.end() - 1  # points to opening '{'
    depth = 0
    in_str = None
    in_line_comment = False
    in_block_comment = False
    n = len(text)
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if in_line_comment:
            if c == "\n":
                in_line_comment = False
        elif in_block_comment:
            if c == "*" and nxt == "/":
                in_block_comment = False
                i += 1
        elif in_str:
            if c == "\\":
                i += 1
            elif c == in_str:
                in_str = None
        else:
            if c == "/" and nxt == "/":
                in_line_comment = True
                i += 1
            elif c == "/" and nxt == "*":
                in_block_comment = True
                i += 1
            elif c in ('"', "'"):
                in_str = c
            elif c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    return (m.start(), i + 1)
        i += 1
    return None


def check_patches(text: str):
    checks = {
        "Version (-p4 tag)": bool(re.search(r"Version\s+\d+\.\d+\.\d+[A-Za-z0-9]*-p4", text)),
        "Patch 1 (128K/256K pre-buffer & underrun recovery)": (
            "s_pwsPrebufStartMs" in text and "Buffer underrun -> rebuffering..." in text
        ),
        "Patch 2 (APLL I2S clock)": "I2S_CLK_SRC_APLL" in text,
        "Patch 3 (Fast dead-socket exit)": (
            "m_dataMode != AUDIO_LOCALFILE && !m_client->connected()" in text
        ),
        "Patch 4 (64-bit Q30 Gain + safe antiAutoMute)": (
            "1073741824.0f" in text and "i + 1 < len; i += 2" in text
        ),
        "Patch 5 (Multi-band EQ headroom + flat bypass + softLimit)": (
            "total_boost_db = maxBoost" in text and "softLimit(" in text
        ),
        "Patch 6 (8x lower Core 0 FFT load)": (
            "Run FFT only when emitting a spectrum frame" in text
        ),
        "Patch 7 (HLS spin fix + pre-stream EOF fix)": (
            "uint8_t tsLoopCnt = 0;" in text and "Stream socket closed -> reconnecting..." in text
        ),
        "Patch 8 (VLC User-Agent + 8x TLS drain + SamplesBuff guard)": (
            "VLC/3.0.21 LibVLC/3.0.21" in text and "drainPass < 8" in text and "SamplesBuff.bufferFilled() == 0" in text
        ),
    }
    return [name for name, ok in checks.items() if not ok]


def find_duplicate_libdeps():
    dups = []
    if LIBDEPS_DIR.exists():
        for env_dir in LIBDEPS_DIR.iterdir():
            cand = env_dir / "ESP32-audioI2S"
            if cand.exists():
                dups.append(cand)
    return dups


def apply_all_patches(path: Path) -> bool:
    if not path.exists():
        print(f"[ERROR] Missing file: {path}")
        return False

    was_readonly = not os.access(path, os.W_OK)
    if was_readonly:
        os.chmod(path, stat.S_IWRITE | stat.S_IREAD)

    raw = path.read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")
    backup = path.with_suffix(".cpp.orig")
    if not backup.exists():
        shutil.copy2(path, backup)

    text = raw

    # Tag version with -p4
    if not re.search(r"Version\s+\d+\.\d+\.\d+[A-Za-z0-9]*-p4", text):
        text, n = re.subn(r"(Version\s+\d+\.\d+\.\d+[A-Za-z0-9]*)", r"\1-p4", text, count=1)
        if n == 0:
            print("[WARN] Could not locate Version string to tag -p4.")

    # Patch 1: processWebStream() pre-buffering & underrun recovery
    if "s_pwsPrebufStartMs" not in text:
        span = find_func_span(text, r"void\s+Audio::processWebStream\s*\(\s*\)\s*\{")
        if not span:
            print("[ERROR] Could not find Audio::processWebStream()")
            return False
        body = text[span[0]:span[1]]
        body = re.sub(
            r"(if\s*\(m_dataMode\s*!=\s*AUDIO_DATA\)\s*return;[^\n]*\n)",
            r"\1    static uint32_t s_pwsPrebufStartMs = 0;\n    static bool     s_pwsWasUnderrun   = false;\n",
            body,
            count=1,
        )
        body = re.sub(
            r"(m_f_firstCall\s*=\s*false;\n)",
            r"\1        s_pwsPrebufStartMs = 0;\n        s_pwsWasUnderrun   = false;\n",
            body,
            count=1,
        )
        ready_span = find_func_span(
            body,
            r"if\s*\(\(\(InBuff\.bufferFilled\(\)\s*>\s*m_pwst\.maxFrameSize\)\s*\|\|\s*\(m_f_allDataReceived\)\)\s*&&\s*!m_f_stream\)[^{]*\{",
        )
        if not ready_span:
            print("[ERROR] Could not locate stream-ready block inside processWebStream()")
            return False
        new_ready = """if (!m_f_stream) {
        if (s_pwsPrebufStartMs == 0) s_pwsPrebufStartMs = millis();
        const size_t   minStart = std::min<size_t>(m_pwst.maxFrameSize + 2048, InBuff.getBufsize() / 2);
        const size_t   hiTarget = s_pwsWasUnderrun ? 262144 : 131072;
        const size_t   hiStart  = std::min<size_t>(hiTarget, InBuff.getBufsize() / 2);
        const uint32_t maxWait  = s_pwsWasUnderrun ? 6500UL : ((m_codec == CODEC_AAC) ? 3500UL : 1200UL);
        const uint32_t elapsed  = millis() - s_pwsPrebufStartMs;
        const size_t   filled   = InBuff.bufferFilled();
        bool ready = m_f_allDataReceived ||
                     (filled >= hiStart) ||
                     (filled > minStart && (m_f_tts || (m_codec != CODEC_AAC && m_codec != CODEC_MP3) || elapsed >= maxWait));
        if (ready) {
            info(*this, Audio::evt_info, "stream ready ({} bytes in {} ms)", (unsigned)filled, (unsigned)elapsed);
            m_f_stream = true;
            s_pwsPrebufStartMs = 0;
        }
    } else {
        s_pwsPrebufStartMs = 0;
        if (!m_f_allDataReceived && !m_f_eof && !m_f_tts && m_pwst.f_clientIsConnected &&
            (m_codec == CODEC_AAC || m_codec == CODEC_MP3) && InBuff.bufferFilled() < m_pwst.maxFrameSize && SamplesBuff.bufferFilled() == 0) {
            m_f_stream = false;
            s_pwsWasUnderrun   = true;
            s_pwsPrebufStartMs = millis();
            info(*this, Audio::evt_info, "Buffer underrun -> rebuffering...");
        }
    }"""
        body = body[:ready_span[0]] + new_ready + body[ready_span[1]:]
        text = text[:span[0]] + body + text[span[1]:]

    # Patch 2: APLL I2S clock in i2s_config()
    if "I2S_CLK_SRC_APLL" not in text:
        span = find_func_span(text, r"bool\s+Audio::i2s_config\s*\(\s*\)\s*\{")
        if not span:
            print("[ERROR] Could not find Audio::i2s_config()")
            return False
        body = text[span[0]:span[1]]
        apll_block = (
            "#if defined(SOC_I2S_SUPPORTS_APLL) && SOC_I2S_SUPPORTS_APLL\n"
            "    m_i2s_std_cfg.clk_cfg.clk_src = I2S_CLK_SRC_APLL;\n"
            "#else\n"
            "    m_i2s_std_cfg.clk_cfg.clk_src = I2S_CLK_SRC_DEFAULT;\n"
            "#endif"
        )
        body, n = re.subn(
            r"\s*m_i2s_std_cfg\.clk_cfg\.clk_src\s*=\s*I2S_CLK_SRC_DEFAULT;",
            "\n" + apll_block,
            body,
            count=1,
        )
        if n == 0:
            print("[ERROR] Could not patch clk_src in i2s_config()")
            return False
        text = text[:span[0]] + body + text[span[1]:]

    # Patch 3: Fast dead-socket exit in audioFileRead(uint16_t timeout_ms)
    if "m_dataMode != AUDIO_LOCALFILE && !m_client->connected()" not in text:
        span = find_func_span(text, r"int32_t\s+Audio::audioFileRead\s*\(\s*uint16_t\s+timeout_ms\s*\)\s*\{")
        if not span:
            print("[ERROR] Could not find Audio::audioFileRead(uint16_t timeout_ms)")
            return False
        body = text[span[0]:span[1]]
        body, n = re.subn(
            r"(if\s*\(res\s*>=\s*0\)\s*break;\n)",
            r"\1        if (m_dataMode != AUDIO_LOCALFILE && !m_client->connected()) {\n            return -1;\n        }\n",
            body,
            count=1,
        )
        if n == 0:
            print("[ERROR] Could not patch audioFileRead(uint16_t timeout_ms)")
            return False
        text = text[:span[0]] + body + text[span[1]:]

    # Patch 4a: 64-bit Q30 Gain()
    span = find_func_span(text, r"void\s+Audio::Gain\s*\([^)]*\)\s*\{")
    if not span:
        print("[ERROR] Could not find Audio::Gain()")
        return False
    new_gain = """void Audio::Gain(int32_t* buff, size_t len) {
    const int64_t gL = static_cast<int64_t>(fminf(fmaxf(m_audio_items.limiter[LEFTCHANNEL],  0.0f), 1.0f) * 1073741824.0f);
    const int64_t gR = static_cast<int64_t>(fminf(fmaxf(m_audio_items.limiter[RIGHTCHANNEL], 0.0f), 1.0f) * 1073741824.0f);
    for (size_t i = 0; i + 1 < len; i += 2) {
        buff[i]     = static_cast<int32_t>((static_cast<int64_t>(buff[i])     * gL) >> 30);
        buff[i + 1] = static_cast<int32_t>((static_cast<int64_t>(buff[i + 1]) * gR) >> 30);
    }
}"""
    text = text[:span[0]] + new_gain + text[span[1]:]

    # Patch 4b: Safe antiAutoMute()
    span = find_func_span(text, r"void\s+Audio::antiAutoMute\s*\([^)]*\)\s*\{")
    if not span:
        print("[ERROR] Could not find Audio::antiAutoMute()")
        return False
    new_aam = """void Audio::antiAutoMute(int32_t* buff, size_t len) {
    bool allZero = true;
    for (size_t i = 0; i + 1 < len; i += 2) {
        if ((buff[i] != 0) || (buff[i + 1] != 0)) {
            allZero = false;
            break;
        }
    }
    if (allZero) {
        AUDIO_LOG_DEBUG("all zero");
        for (size_t i = 0; i + 1 < len; i += 2) {
            int32_t v = ((i >> 1) & 1) ? 256 : -256;
            buff[i] = v;
            buff[i + 1] = v;
        }
    }
}"""
    text = text[:span[0]] + new_aam + text[span[1]:]

    # Patch 5a: Multi-band headroom IIR_calculateCoefficients()
    span = find_func_span(text, r"void\s+Audio::IIR_calculateCoefficients\s*\(\s*\)\s*\{")
    if not span:
        print("[ERROR] Could not find Audio::IIR_calculateCoefficients()")
        return False
    new_iir_coeff = """void Audio::IIR_calculateCoefficients() {
    AUDIO_LOG_DEBUG("gain gain_ls_db {}, gain gain_peq_db {}, gain gain_hs_db {}", m_audio_items.gain_ls_db, m_audio_items.gain_peq_db, m_audio_items.gain_hs_db);
    const float FcLS   = settings.FREQ_LS_HZ;
    const float FcPKEQ = settings.FREQ_PEAK_HZ;
    const float FcHS   = settings.FREQ_HS_HZ;
    const float QS     = settings.QUALITY_SLOPE;
    float normFreqLS  = FcLS   / m_i2s_items.sampleRate;
    float normFreqPEQ = FcPKEQ / m_i2s_items.sampleRate;
    float normFreqHS  = FcHS   / m_i2s_items.sampleRate;
    float maxBoost       = fmaxf(fmaxf(fmaxf(0.0f, m_audio_items.gain_ls_db), m_audio_items.gain_peq_db), m_audio_items.gain_hs_db);
    float sumBoost       = fmaxf(0.0f, m_audio_items.gain_ls_db) + 0.5f * fmaxf(0.0f, m_audio_items.gain_peq_db) + fmaxf(0.0f, m_audio_items.gain_hs_db);
    float total_boost_db = maxBoost + ((sumBoost > maxBoost) ? 0.35f * (sumBoost - maxBoost) : 0.0f);
    m_audio_items.pre_gain = powf(10.0f, -total_boost_db / 20.0f);
    auto dsps_biquad_gen_peakingEQ_f32 = [&](float* c, float f, float g, const float Q) -> void {
        float A     = powf(10.0f, g / 40.0f);
        float w0    = 2.0f * M_PI * f;
        float cw    = cosf(w0);
        float sw    = sinf(w0);
        float alpha = sw / (2.0f * Q);
        float b0    = 1.0f + alpha * A;
        float b1    = -2.0f * cw;
        float b2    = 1.0f - alpha * A;
        float a0    = 1.0f + alpha / A;
        float a1    = -2.0f * cw;
        float a2    = 1.0f - alpha / A;
        c[0] = b0 / a0; c[1] = b1 / a0; c[2] = b2 / a0; c[3] = a1 / a0; c[4] = a2 / a0;
    };
    dsps_biquad_gen_lowShelf_f32(m_audio_items.coeffs[LOWSHELF],   normFreqLS,  m_audio_items.gain_ls_db,  QS);
    dsps_biquad_gen_peakingEQ_f32(m_audio_items.coeffs[PEAKINGEQ], normFreqPEQ, m_audio_items.gain_peq_db, QS);
    dsps_biquad_gen_highShelf_f32(m_audio_items.coeffs[HIFGSHELF], normFreqHS,  m_audio_items.gain_hs_db,  QS);
}"""
    text = text[:span[0]] + new_iir_coeff + text[span[1]:]

    # Patch 5b: Flat EQ bypass + soft-knee limiter IIR_filter()
    span = find_func_span(text, r"void\s+Audio::IIR_filter\s*\([^)]*\)\s*\{")
    if not span:
        print("[ERROR] Could not find Audio::IIR_filter()")
        return False
    new_iir_filt = """void Audio::IIR_filter(int32_t* buff, size_t len) {
    if (fabsf(m_audio_items.gain_ls_db) < 0.05f &&
        fabsf(m_audio_items.gain_peq_db) < 0.05f &&
        fabsf(m_audio_items.gain_hs_db) < 0.05f) {
        return;
    }
    auto softLimit = [](float x) -> int32_t {
        constexpr float kKnee = 1932735283.0f;
        constexpr float kRem  =  214748237.0f;
        if (x > kKnee) {
            float u = x - kKnee;
            x = kKnee + (kRem * u) / (kRem + u);
        } else if (x < -kKnee) {
            float u = -x - kKnee;
            x = -(kKnee + (kRem * u) / (kRem + u));
        }
        return static_cast<int32_t>(x);
    };
    int32_t* s32;
    float    s[2];
    for (size_t i = 0; i < len / 2; i++) {
        s32 = buff + (i * 2);
        s[LEFTCHANNEL]  = static_cast<float>(s32[LEFTCHANNEL])  * m_audio_items.pre_gain;
        s[RIGHTCHANNEL] = static_cast<float>(s32[RIGHTCHANNEL]) * m_audio_items.pre_gain;
        dsps_biquad_sf32(s, s, 1, m_audio_items.coeffs[0], m_audio_items.state_biquad[0]);
        dsps_biquad_sf32(s, s, 1, m_audio_items.coeffs[1], m_audio_items.state_biquad[1]);
        dsps_biquad_sf32(s, s, 1, m_audio_items.coeffs[2], m_audio_items.state_biquad[2]);
        s32[LEFTCHANNEL]  = softLimit(s[LEFTCHANNEL]);
        s32[RIGHTCHANNEL] = softLimit(s[RIGHTCHANNEL]);
    }
}"""
    text = text[:span[0]] + new_iir_filt + text[span[1]:]

    # Patch 6: Run 512-pt FFT only when emitting a spectrum frame (8x lower Core 0 CPU)
    if "Run FFT only when emitting a spectrum frame" not in text:
        old_fft_top = """            if (m_fft_items.samples_buffer_index == m_fft_items.FFT_SIZE) {
                //----------------------------------------------------------------------------------
                // FFT
                //----------------------------------------------------------------------------------
                for (uint16_t i = 0; i < m_fft_items.FFT_SIZE; i++) {
                    m_fft_items.fft_in[2 * i] = (float)m_fft_items.samples_buffer[i] * m_fft_items.window[i]; // Real part
                    m_fft_items.fft_in[2 * i + 1] = 0.0f;                                                     // Imaginary part
                }
                dsps_fft2r_fc32(m_fft_items.fft_in.get(), m_fft_items.FFT_SIZE);
                // Bit-Reversal
                dsps_bit_rev_fc32(m_fft_items.fft_in.get(), m_fft_items.FFT_SIZE);
                // Convert the output to standard frequency format
                dsps_cplx2reC_fc32(m_fft_items.fft_in.get(), m_fft_items.FFT_SIZE);
                //----------------------------------------------------------------------------------
                memmove(m_fft_items.samples_buffer.get(), m_fft_items.samples_buffer.get() + (m_fft_items.FFT_SIZE / 2), (m_fft_items.FFT_SIZE / 2) * sizeof(int16_t));
                m_fft_items.samples_buffer_index = m_fft_items.FFT_SIZE / 2;

                m_fft_items.count += m_fft_items.FFT_SIZE / 2;
                if (m_fft_items.count >= m_fft_items.samps_x_ms) {
                    m_fft_items.count -= m_fft_items.samps_x_ms;"""
        new_fft_top = """            if (m_fft_items.samples_buffer_index == m_fft_items.FFT_SIZE) {
                m_fft_items.count += m_fft_items.FFT_SIZE / 2;
                if (m_fft_items.count >= m_fft_items.samps_x_ms) {
                    m_fft_items.count -= m_fft_items.samps_x_ms;
                    // Run FFT only when emitting a spectrum frame (8x lower Core 0 CPU)
                    for (uint16_t j = 0; j < m_fft_items.FFT_SIZE; j++) {
                        m_fft_items.fft_in[2 * j] = (float)m_fft_items.samples_buffer[j] * m_fft_items.window[j];
                        m_fft_items.fft_in[2 * j + 1] = 0.0f;
                    }
                    dsps_fft2r_fc32(m_fft_items.fft_in.get(), m_fft_items.FFT_SIZE);
                    dsps_bit_rev_fc32(m_fft_items.fft_in.get(), m_fft_items.FFT_SIZE);
                    dsps_cplx2reC_fc32(m_fft_items.fft_in.get(), m_fft_items.FFT_SIZE);"""
        old_fft_end = """                    info(*this, Audio::evt_spectrum, m_fft_items.delayed_display_vec, m_fft_items.delayed_peak_vec);
                }
            }"""
        new_fft_end = """                    info(*this, Audio::evt_spectrum, m_fft_items.delayed_display_vec, m_fft_items.delayed_peak_vec);
                }
                memmove(m_fft_items.samples_buffer.get(), m_fft_items.samples_buffer.get() + (m_fft_items.FFT_SIZE / 2), (m_fft_items.FFT_SIZE / 2) * sizeof(int16_t));
                m_fft_items.samples_buffer_index = m_fft_items.FFT_SIZE / 2;
            }"""
        if old_fft_top in text and old_fft_end in text:
            text = text.replace(old_fft_top, new_fft_top, 1).replace(old_fft_end, new_fft_end, 1)

    path.write_text(text, encoding="utf-8", newline="\n")
    if was_readonly:
        os.chmod(path, stat.S_IREAD)

    missing = check_patches(text)
    if missing:
        print("[ERROR] Patch verification failed after apply:", missing)
        return False
    print("[OK] All 6 WebRadio OS custom audio patches applied and verified.")
    return True


def verify_build_guard(pio_env=None):
    dups = find_duplicate_libdeps()
    if dups:
        print("\n[ERROR] Duplicate ESP32-audioI2S detected in .pio/libdeps:")
        for d in dups:
            print(f"  - {d}")
        print("Remove it and keep ESP32-audioI2S commented out in platformio.ini.\n")
        if pio_env:
            pio_env.Exit(1)
        return False

    if not AUDIO_CPP.exists():
        print(f"\n[ERROR] Local Audio.cpp missing: {AUDIO_CPP}\n")
        if pio_env:
            pio_env.Exit(1)
        return False

    text = AUDIO_CPP.read_text(encoding="utf-8", errors="replace")
    missing = check_patches(text)
    if missing:
        print("\n[ERROR] WebRadio OS Audio.cpp guard failed! Missing patches:")
        for m in missing:
            print(f"  - {m}")
        print('Run: & "$env:USERPROFILE\\.platformio\\penv\\Scripts\\python.exe" scripts\\verify_audio_patches.py --apply\n')
        if pio_env:
            pio_env.Exit(1)
        return False

    print("[WebRadio OS] Audio.cpp verified: all 8 custom patches intact (no duplicate libdeps).")
    return True


if _PIO_ENV is not None:
    verify_build_guard(_PIO_ENV)
elif __name__ == "__main__":
    if "--apply" in sys.argv:
        sys.exit(0 if apply_all_patches(AUDIO_CPP) else 1)
    else:
        sys.exit(0 if verify_build_guard(None) else 1)
