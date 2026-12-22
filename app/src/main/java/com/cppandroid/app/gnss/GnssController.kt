package com.cppandroid.app.gnss

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.location.GnssStatus
import android.location.Location
import android.location.LocationListener
import android.location.LocationManager
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import com.cppandroid.app.R

/**
 * Owns Android GNSS subscriptions and publishes immutable UI state on the main thread.
 * Native processing stays inside [NativeGnssBridge].
 */
class GnssController(
    private val context: Context,
    private val bridge: NativeGnssBridge,
    private val onState: (GnssUiState) -> Unit,
) {
    private val locationManager = context.getSystemService(Context.LOCATION_SERVICE) as LocationManager
    private val mainHandler = Handler(Looper.getMainLooper())

    private var sessionWanted = false
    private var listening = false
    private var sessionId = 0L
    private var permissionDenied = false
    private var status = SessionStatus.OFF
    private var message = ""

    private var lastLocation: Location? = null
    private var ttffMs: Int? = null
    private var sessionStartElapsedMs = 0L
    private var timeToFirstLocationMs: Long? = null

    private var constellationMask = 0xFF
    private var usedOnly = false
    private var sortMode = SortMode.DEFAULT
    private var selectedKey: Long? = null

    private val ageTicker = object : Runnable {
        override fun run() {
            if (sessionWanted) {
                publish()
                mainHandler.postDelayed(this, 1000L)
            }
        }
    }

    private val locationListener = LocationListener { location ->
        if (!listening || location.provider != LocationManager.GPS_PROVIDER) {
            return@LocationListener
        }
        lastLocation = location
        if (timeToFirstLocationMs == null && sessionStartElapsedMs > 0L) {
            timeToFirstLocationMs = SystemClock.elapsedRealtime() - sessionStartElapsedMs
        }
        publish()
    }

    private val gnssCallback = object : GnssStatus.Callback() {
        override fun onStarted() {
            if (!listening) return
            if (status == SessionStatus.OFF || status == SessionStatus.SEARCHING) {
                status = SessionStatus.SEARCHING
                message = context.getString(R.string.status_searching)
            }
            publish()
        }

        override fun onStopped() {
            if (!listening) return
            publish()
        }

        override fun onFirstFix(ttffMillis: Int) {
            if (!listening) return
            ttffMs = ttffMillis
            publish()
        }

        override fun onSatelliteStatusChanged(status: GnssStatus) {
            if (!listening) return
            ingestStatus(status)
            publish()
        }
    }

    fun currentState(): GnssUiState = buildState()

    fun setSessionWanted(wanted: Boolean) {
        sessionWanted = wanted
        if (!wanted) {
            stopListening(resetData = true)
            status = SessionStatus.OFF
            message = context.getString(R.string.status_off)
        }
        publish()
    }

    fun onHostResume() {
        if (sessionWanted) {
            startListeningIfAllowed()
        } else {
            publish()
        }
        mainHandler.removeCallbacks(ageTicker)
        mainHandler.post(ageTicker)
    }

    fun onHostPause() {
        // Foreground-only: drop subscriptions while the screen is inactive.
        // The user-selected session is restored in onHostResume.
        stopListening(resetData = false)
        mainHandler.removeCallbacks(ageTicker)
    }

    fun onPermissionResult(fineGranted: Boolean, coarseGranted: Boolean) {
        permissionDenied = !fineGranted
        if (!sessionWanted) {
            publish()
            return
        }
        if (fineGranted) {
            startListeningIfAllowed()
        } else if (coarseGranted) {
            status = SessionStatus.APPROXIMATE_ONLY
            message = context.getString(R.string.status_approximate)
            publish()
        } else {
            status = SessionStatus.NO_PERMISSION
            message = context.getString(R.string.status_no_permission)
            publish()
        }
    }

    fun markPermissionDenied() {
        permissionDenied = true
        status = SessionStatus.NO_PERMISSION
        message = context.getString(R.string.status_no_permission)
        publish()
    }

    fun setFilter(mask: Int, usedOnly: Boolean) {
        constellationMask = mask and 0xFF
        this.usedOnly = usedOnly
        publish()
    }

    fun setSortMode(mode: SortMode) {
        sortMode = mode
        publish()
    }

    fun selectSatellite(key: Long?) {
        selectedKey = key
        publish()
    }

    fun needsPermissionRequest(): Boolean {
        return sessionWanted && !hasFineLocation()
    }

    fun hasFineLocation(): Boolean {
        return context.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) ==
            PackageManager.PERMISSION_GRANTED
    }

    fun hasCoarseLocation(): Boolean {
        return context.checkSelfPermission(Manifest.permission.ACCESS_COARSE_LOCATION) ==
            PackageManager.PERMISSION_GRANTED
    }

    fun release() {
        sessionWanted = false
        stopListening(resetData = true)
        mainHandler.removeCallbacks(ageTicker)
        bridge.close()
    }

    private fun startListeningIfAllowed() {
        if (!sessionWanted || listening) {
            publish()
            return
        }
        if (!hasFineLocation()) {
            status = if (hasCoarseLocation()) SessionStatus.APPROXIMATE_ONLY else SessionStatus.NO_PERMISSION
            message = context.getString(
                if (hasCoarseLocation()) R.string.status_approximate else R.string.status_no_permission,
            )
            publish()
            return
        }
        if (!locationManager.allProviders.contains(LocationManager.GPS_PROVIDER)) {
            status = SessionStatus.NO_PROVIDER
            message = context.getString(R.string.status_no_provider)
            publish()
            return
        }
        if (!locationManager.isProviderEnabled(LocationManager.GPS_PROVIDER)) {
            status = SessionStatus.LOCATION_DISABLED
            message = context.getString(R.string.status_location_disabled)
            publish()
            return
        }

        sessionId += 1
        lastLocation = null
        ttffMs = null
        timeToFirstLocationMs = null
        sessionStartElapsedMs = SystemClock.elapsedRealtime()
        bridge.startSession(sessionId)
        try {
            locationManager.requestLocationUpdates(
                LocationManager.GPS_PROVIDER,
                1000L,
                0f,
                locationListener,
                Looper.getMainLooper(),
            )
            val registered = if (Build.VERSION.SDK_INT >= 30) {
                locationManager.registerGnssStatusCallback(context.mainExecutor, gnssCallback)
            } else {
                locationManager.registerGnssStatusCallback(gnssCallback, mainHandler)
            }
            if (!registered) {
                stopListening(resetData = true)
                status = SessionStatus.ERROR
                message = context.getString(R.string.status_register_failed)
                publish()
                return
            }
            listening = true
            status = SessionStatus.SEARCHING
            message = context.getString(R.string.status_searching)
        } catch (security: SecurityException) {
            stopListening(resetData = true)
            status = SessionStatus.NO_PERMISSION
            message = context.getString(R.string.status_no_permission)
        } catch (error: RuntimeException) {
            stopListening(resetData = true)
            status = SessionStatus.ERROR
            message = context.getString(R.string.status_error, error.javaClass.simpleName)
        }
        publish()
    }

    private fun stopListening(resetData: Boolean) {
        if (listening) {
            try {
                locationManager.removeUpdates(locationListener)
            } catch (_: RuntimeException) {
            }
            try {
                locationManager.unregisterGnssStatusCallback(gnssCallback)
            } catch (_: RuntimeException) {
            }
        }
        listening = false
        if (resetData) {
            bridge.resetSession()
            lastLocation = null
            ttffMs = null
            timeToFirstLocationMs = null
            selectedKey = null
        } else {
            bridge.stopSession()
        }
    }

    private fun ingestStatus(gnssStatus: GnssStatus) {
        val count = gnssStatus.satelliteCount.coerceAtMost(NativeGnssBridge.MAX_SIGNALS)
        val constellations = IntArray(count)
        val svids = IntArray(count)
        val azimuth = FloatArray(count)
        val elevation = FloatArray(count)
        val cn0 = FloatArray(count)
        val frequency = DoubleArray(count)
        val flags = IntArray(count)
        for (i in 0 until count) {
            constellations[i] = gnssStatus.getConstellationType(i)
            svids[i] = gnssStatus.getSvid(i)
            azimuth[i] = gnssStatus.getAzimuthDegrees(i)
            elevation[i] = gnssStatus.getElevationDegrees(i)
            cn0[i] = gnssStatus.getCn0DbHz(i)
            var flag = 0
            if (gnssStatus.usedInFix(i)) flag = flag or NativeGnssBridge.FLAG_USED
            if (gnssStatus.hasEphemerisData(i)) flag = flag or NativeGnssBridge.FLAG_EPH
            if (gnssStatus.hasAlmanacData(i)) flag = flag or NativeGnssBridge.FLAG_ALM
            if (Build.VERSION.SDK_INT >= 26 && gnssStatus.hasCarrierFrequencyHz(i)) {
                frequency[i] = gnssStatus.getCarrierFrequencyHz(i).toDouble()
                flag = flag or NativeGnssBridge.FLAG_FREQ
            }
            flags[i] = flag
        }
        bridge.updateSnapshot(
            sessionId,
            SystemClock.elapsedRealtimeNanos(),
            count,
            constellations,
            svids,
            azimuth,
            elevation,
            cn0,
            frequency,
            flags,
        )
    }

    private fun publish() {
        onState(buildState())
    }

    private fun buildState(): GnssUiState {
        val nowNs = SystemClock.elapsedRealtimeNanos()
        val location = lastLocation
        var ageMs: Long? = null
        var freshFix = false
        if (location != null) {
            val locationNs = location.elapsedRealtimeNanos
            ageMs = ((nowNs - locationNs) / 1_000_000L).coerceAtLeast(0L)
            freshFix = !bridge.isLocationStale(locationNs, nowNs, NativeGnssBridge.STALE_NS)
        }

        var resolved = status
        var resolvedMessage = message
        if (sessionWanted && listening) {
            resolved = when {
                location == null -> SessionStatus.SEARCHING
                freshFix -> SessionStatus.FIX
                else -> SessionStatus.STALE
            }
            resolvedMessage = context.getString(
                when (resolved) {
                    SessionStatus.FIX -> R.string.status_fix
                    SessionStatus.STALE -> R.string.status_stale
                    else -> R.string.status_searching
                },
            )
        } else if (!sessionWanted) {
            resolved = SessionStatus.OFF
            resolvedMessage = context.getString(R.string.status_off)
        }

        val satellites = if (bridge.hasFrame() || listening) {
            bridge.copyView(constellationMask, usedOnly, sortMode)
        } else {
            emptyList()
        }
        val selected = satellites.firstOrNull { it.key == selectedKey }
            ?: bridge.copyView(0xFF, false, SortMode.DEFAULT).firstOrNull { it.key == selectedKey }
        val history = if (selected != null) {
            bridge.copyHistory(selected.constellation, selected.svid)
        } else {
            emptyList()
        }
        val stats = if (selected != null) {
            bridge.historyStats(selected.constellation, selected.svid)
        } else {
            HistoryStats(false, Float.NaN, Float.NaN, Float.NaN, 0)
        }

        return GnssUiState(
            status = resolved,
            sessionWanted = sessionWanted,
            listening = listening,
            message = resolvedMessage,
            latitudeDeg = location?.latitude,
            longitudeDeg = location?.longitude,
            altitudeM = if (location?.hasAltitude() == true) location.altitude else null,
            speedKmh = if (location?.hasSpeed() == true) location.speed * 3.6f else null,
            bearingDeg = if (location?.hasBearing() == true) location.bearing else null,
            accuracyM = if (location?.hasAccuracy() == true) location.accuracy else null,
            locationAgeMs = ageMs,
            locationTimeMs = location?.time,
            ttffMs = ttffMs,
            timeToFirstLocationMs = timeToFirstLocationMs,
            uniqueDetected = bridge.uniqueDetected(),
            uniqueUsed = bridge.uniqueUsed(),
            hasFrame = bridge.hasFrame(),
            satellites = satellites,
            selectedKey = selectedKey,
            history = history,
            historyStats = stats,
            constellationMask = constellationMask,
            usedOnly = usedOnly,
            sortMode = sortMode,
        )
    }
}
