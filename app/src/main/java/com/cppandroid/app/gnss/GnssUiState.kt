package com.cppandroid.app.gnss

enum class SessionStatus {
    OFF,
    SEARCHING,
    FIX,
    STALE,
    NO_PERMISSION,
    APPROXIMATE_ONLY,
    LOCATION_DISABLED,
    NO_PROVIDER,
    ERROR,
}

enum class SortMode(val nativeCode: Int) {
    DEFAULT(0),
    CN0(1),
    ELEVATION(2),
    SVID(3),
}

data class SignalObservation(
    val constellation: Int,
    val svid: Int,
    val azimuthDeg: Float,
    val elevationDeg: Float,
    val cn0DbHz: Float,
    val carrierFrequencyHz: Double?,
    val usedInFix: Boolean,
    val hasEphemeris: Boolean,
    val hasAlmanac: Boolean,
)

data class SatelliteRow(
    val constellation: Int,
    val svid: Int,
    val azimuthDeg: Float,
    val elevationDeg: Float,
    val cn0DbHz: Float?,
    val carrierFrequencyHz: Double?,
    val usedInFix: Boolean,
    val hasEphemeris: Boolean,
    val hasAlmanac: Boolean,
    val geometryValid: Boolean,
    val skyX: Float,
    val skyY: Float,
    val signals: List<SignalObservation>,
) {
    val key: Long get() = (constellation.toLong() shl 32) or (svid.toLong() and 0xffffffffL)
}

data class HistoryPoint(
    val timestampNs: Long,
    val cn0DbHz: Float,
)

data class HistoryStats(
    val hasData: Boolean,
    val meanDbHz: Float,
    val minDbHz: Float,
    val maxDbHz: Float,
    val sampleCount: Int,
)

data class GnssUiState(
    val status: SessionStatus = SessionStatus.OFF,
    val sessionWanted: Boolean = false,
    val listening: Boolean = false,
    val message: String = "",
    val latitudeDeg: Double? = null,
    val longitudeDeg: Double? = null,
    val altitudeM: Double? = null,
    val speedKmh: Float? = null,
    val bearingDeg: Float? = null,
    val accuracyM: Float? = null,
    val locationAgeMs: Long? = null,
    val locationTimeMs: Long? = null,
    val ttffMs: Int? = null,
    val timeToFirstLocationMs: Long? = null,
    val uniqueDetected: Int = 0,
    val uniqueUsed: Int = 0,
    val hasFrame: Boolean = false,
    val satellites: List<SatelliteRow> = emptyList(),
    val selectedKey: Long? = null,
    val history: List<HistoryPoint> = emptyList(),
    val historyStats: HistoryStats = HistoryStats(false, Float.NaN, Float.NaN, Float.NaN, 0),
    val constellationMask: Int = 0xFF,
    val usedOnly: Boolean = false,
    val sortMode: SortMode = SortMode.DEFAULT,
)
