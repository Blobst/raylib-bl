// AU-08: ExportWave shadows its result and finalizes even after a failed
// init. Use the same bundled writer, with the adapter's in-memory ownership.
static bool rlb_compat_wav(Wave wave, EncodedWave *out)
{
    drwav_data_format format = {
        .container = drwav_container_riff,
        .format = wave.sampleSize == 32 ? DR_WAVE_FORMAT_IEEE_FLOAT : DR_WAVE_FORMAT_PCM,
        .channels = wave.channels, .sampleRate = wave.sampleRate, .bitsPerSample = wave.sampleSize,
    };
    drwav wav = {0};
    EncodedWave data = {0};
    bool ok = drwav_init_memory_write(&wav, &data.data, &data.size, &format, NULL);
    if (ok) {
        ok = drwav_write_pcm_frames(&wav, wave.frameCount, wave.data) == wave.frameCount;
        if (drwav_uninit(&wav) != DRWAV_SUCCESS) ok = false;
    }
    if (!ok || !data.data || !data.size) {
        drwav_free(data.data, NULL);
        return false;
    }
    *out = data;
    return true;
}
