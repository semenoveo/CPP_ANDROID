package com.cppandroid.app.gnss

/**
 * JNI facade for libcppandroid.so.
 *
 * Batch input, one call per GnssStatus callback, parallel arrays of length [count]:
 * constellations, svids, azimuthDeg, elevationDeg, cn0DbHz, carrierFrequencyHz, flags.
 * flags: bit0 usedInFix, bit1 ephemeris, bit2 almanac, bit3 has carrier frequency.
 * A missing frequency is indicated only by the flag; 0 Hz is never used as "unknown".
 */
class NativeGnssBridge {
    private var handle: Long = nativeCreate()

    val isReady: Boolean get() = handle != 0L

    fun startSession(sessionId: Long) {
        if (handle != 0L) nativeStartSession(handle, sessionId)
    }

    fun stopSession() {
        if (handle != 0L) nativeStopSession(handle)
    }

    fun resetSession() {
        if (handle != 0L) nativeResetSession(handle)
    }

    fun updateSnapshot(
        sessionId: Long,
        timestampNs: Long,
        count: Int,
        constellations: IntArray,
        svids: IntArray,
        azimuthDeg: FloatArray,
        elevationDeg: FloatArray,
        cn0DbHz: FloatArray,
        carrierFrequencyHz: DoubleArray,
        flags: IntArray,
    ): Boolean {
        if (handle == 0L) return false
        return nativeUpdateSnapshot(
            handle,
            sessionId,
            timestampNs,
            count,
            constellations,
            svids,
            azimuthDeg,
            elevationDeg,
            cn0DbHz,
            carrierFrequencyHz,
            flags,
        )
    }

    fun uniqueDetected(): Int = if (handle == 0L) 0 else nativeUniqueDetected(handle)

    fun uniqueUsed(): Int = if (handle == 0L) 0 else nativeUniqueUsed(handle)

    fun hasFrame(): Boolean = handle != 0L && nativeHasFrame(handle)

    fun copyView(mask: Int, usedOnly: Boolean, sortMode: SortMode): List<SatelliteRow> {
        if (handle == 0L) return emptyList()
        val satCapacity = MAX_SATELLITES
        val signalCapacity = MAX_SIGNALS
        val satConstellation = IntArray(satCapacity)
        val satSvid = IntArray(satCapacity)
        val satAzimuth = FloatArray(satCapacity)
        val satElevation = FloatArray(satCapacity)
        val satCn0 = FloatArray(satCapacity)
        val satFrequency = DoubleArray(satCapacity)
        val satFlags = IntArray(satCapacity)
        val satSkyX = FloatArray(satCapacity)
        val satSkyY = FloatArray(satCapacity)
        val signalOffsets = IntArray(satCapacity + 1)
        val sigConstellation = IntArray(signalCapacity)
        val sigSvid = IntArray(signalCapacity)
        val sigAzimuth = FloatArray(signalCapacity)
        val sigElevation = FloatArray(signalCapacity)
        val sigCn0 = FloatArray(signalCapacity)
        val sigFrequency = DoubleArray(signalCapacity)
        val sigFlags = IntArray(signalCapacity)

        val satCount = nativeCopyView(
            handle,
            mask,
            usedOnly,
            sortMode.nativeCode,
            satConstellation,
            satSvid,
            satAzimuth,
            satElevation,
            satCn0,
            satFrequency,
            satFlags,
            satSkyX,
            satSkyY,
            signalOffsets,
            sigConstellation,
            sigSvid,
            sigAzimuth,
            sigElevation,
            sigCn0,
            sigFrequency,
            sigFlags,
        )
        if (satCount <= 0) return emptyList()

        val rows = ArrayList<SatelliteRow>(satCount)
        for (i in 0 until satCount) {
            val start = signalOffsets[i].coerceAtLeast(0)
            val end = signalOffsets[i + 1].coerceAtMost(signalCapacity)
            val signals = ArrayList<SignalObservation>((end - start).coerceAtLeast(0))
            for (s in start until end) {
                val flag = sigFlags[s]
                signals.add(
                    SignalObservation(
                        constellation = sigConstellation[s],
                        svid = sigSvid[s],
                        azimuthDeg = sigAzimuth[s],
                        elevationDeg = sigElevation[s],
                        cn0DbHz = sigCn0[s],
                        carrierFrequencyHz = if (flag and FLAG_FREQ != 0) sigFrequency[s] else null,
                        usedInFix = flag and FLAG_USED != 0,
                        hasEphemeris = flag and FLAG_EPH != 0,
                        hasAlmanac = flag and FLAG_ALM != 0,
                    ),
                )
            }
            val flag = satFlags[i]
            val cn0Valid = flag and FLAG_CN0 != 0
            rows.add(
                SatelliteRow(
                    constellation = satConstellation[i],
                    svid = satSvid[i],
                    azimuthDeg = satAzimuth[i],
                    elevationDeg = satElevation[i],
                    cn0DbHz = if (cn0Valid) satCn0[i] else null,
                    carrierFrequencyHz = if (flag and FLAG_FREQ != 0) satFrequency[i] else null,
                    usedInFix = flag and FLAG_USED != 0,
                    hasEphemeris = flag and FLAG_EPH != 0,
                    hasAlmanac = flag and FLAG_ALM != 0,
                    geometryValid = flag and FLAG_GEOM != 0,
                    skyX = satSkyX[i],
                    skyY = satSkyY[i],
                    signals = signals,
                ),
            )
        }
        return rows
    }

    fun copyHistory(constellation: Int, svid: Int): List<HistoryPoint> {
        if (handle == 0L) return emptyList()
        val times = LongArray(MAX_HISTORY)
        val cn0 = FloatArray(MAX_HISTORY)
        val count = nativeCopyHistory(handle, constellation, svid, times, cn0)
        if (count <= 0) return emptyList()
        return List(count) { index -> HistoryPoint(times[index], cn0[index]) }
    }

    fun historyStats(constellation: Int, svid: Int): HistoryStats {
        if (handle == 0L) return HistoryStats(false, Float.NaN, Float.NaN, Float.NaN, 0)
        val values = nativeHistoryStats(handle, constellation, svid) ?: return HistoryStats(
            false,
            Float.NaN,
            Float.NaN,
            Float.NaN,
            0,
        )
        return HistoryStats(
            hasData = values[0] >= 0.5f,
            meanDbHz = values[1],
            minDbHz = values[2],
            maxDbHz = values[3],
            sampleCount = values[4].toInt(),
        )
    }

    fun isLocationStale(locationElapsedNs: Long, nowElapsedNs: Long, thresholdNs: Long): Boolean {
        return nativeIsLocationStale(locationElapsedNs, nowElapsedNs, thresholdNs)
    }

    fun close() {
        val current = handle
        handle = 0L
        if (current != 0L) {
            nativeDestroy(current)
        }
    }

    private external fun nativeCreate(): Long
    private external fun nativeDestroy(handle: Long)
    private external fun nativeStartSession(handle: Long, sessionId: Long)
    private external fun nativeStopSession(handle: Long)
    private external fun nativeResetSession(handle: Long)
    private external fun nativeUpdateSnapshot(
        handle: Long,
        sessionId: Long,
        timestampNs: Long,
        count: Int,
        constellations: IntArray,
        svids: IntArray,
        azimuthDeg: FloatArray,
        elevationDeg: FloatArray,
        cn0DbHz: FloatArray,
        carrierFrequencyHz: DoubleArray,
        flags: IntArray,
    ): Boolean

    private external fun nativeUniqueDetected(handle: Long): Int
    private external fun nativeUniqueUsed(handle: Long): Int
    private external fun nativeHasFrame(handle: Long): Boolean
    private external fun nativeFrameTimestampNs(handle: Long): Long
    private external fun nativeCopyView(
        handle: Long,
        constellationMask: Int,
        usedOnly: Boolean,
        sortMode: Int,
        satConstellation: IntArray,
        satSvid: IntArray,
        satAzimuth: FloatArray,
        satElevation: FloatArray,
        satCn0: FloatArray,
        satFrequencyHz: DoubleArray,
        satFlags: IntArray,
        satSkyX: FloatArray,
        satSkyY: FloatArray,
        signalOffsets: IntArray,
        sigConstellation: IntArray,
        sigSvid: IntArray,
        sigAzimuth: FloatArray,
        sigElevation: FloatArray,
        sigCn0: FloatArray,
        sigFrequencyHz: DoubleArray,
        sigFlags: IntArray,
    ): Int

    private external fun nativeCopyHistory(
        handle: Long,
        constellation: Int,
        svid: Int,
        timestampsNs: LongArray,
        cn0DbHz: FloatArray,
    ): Int

    private external fun nativeHistoryStats(handle: Long, constellation: Int, svid: Int): FloatArray?
    private external fun nativeIsLocationStale(
        locationElapsedNs: Long,
        nowElapsedNs: Long,
        thresholdNs: Long,
    ): Boolean

    companion object {
        const val FLAG_USED = 1
        const val FLAG_EPH = 1 shl 1
        const val FLAG_ALM = 1 shl 2
        const val FLAG_FREQ = 1 shl 3
        const val FLAG_GEOM = 1 shl 4
        const val FLAG_CN0 = 1 shl 5
        const val MAX_SATELLITES = 256
        const val MAX_SIGNALS = 512
        const val MAX_HISTORY = 180
        const val STALE_NS = 10_000_000_000L

        init {
            System.loadLibrary("cppandroid")
        }
    }
}
