package com.cppandroid.app

import android.Manifest
import android.app.Activity
import android.app.AlertDialog
import android.content.Intent
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Bundle
import android.provider.Settings
import android.view.View
import android.widget.AdapterView
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.CheckBox
import android.widget.LinearLayout
import android.widget.ListView
import android.widget.Spinner
import android.widget.TextView
import com.cppandroid.app.gnss.GnssController
import com.cppandroid.app.gnss.GnssUiState
import com.cppandroid.app.gnss.NativeGnssBridge
import com.cppandroid.app.gnss.SatelliteRow
import com.cppandroid.app.gnss.SessionStatus
import com.cppandroid.app.gnss.SortMode
import com.cppandroid.app.ui.GnssFormat
import com.cppandroid.app.ui.SatelliteListAdapter
import com.cppandroid.app.ui.SignalHistoryView
import com.cppandroid.app.ui.SkyPlotView

class MainActivity : Activity() {
    private lateinit var bridge: NativeGnssBridge
    private lateinit var controller: GnssController
    private lateinit var adapter: SatelliteListAdapter

    private lateinit var statusText: TextView
    private lateinit var messageText: TextView
    private lateinit var startStop: Button
    private lateinit var settingsButton: Button
    private lateinit var detectedValue: TextView
    private lateinit var usedValue: TextView
    private lateinit var accuracyValue: TextView
    private lateinit var coordsText: TextView
    private lateinit var motionText: TextView
    private lateinit var timeText: TextView
    private lateinit var skyPlot: SkyPlotView
    private lateinit var skyDetail: TextView
    private lateinit var usedOnly: CheckBox
    private lateinit var sortSpinner: Spinner
    private lateinit var signalView: SignalHistoryView
    private lateinit var signalStats: TextView
    private lateinit var panels: List<View>
    private lateinit var tabs: List<Button>

    private var latest: GnssUiState = GnssUiState()
    private var askedPermission = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        bridge = NativeGnssBridge()
        controller = GnssController(this, bridge) { state ->
            latest = state
            render(state)
        }
        bindViews()
        if (savedInstanceState?.getBoolean(KEY_SESSION) == true) {
            controller.setSessionWanted(true)
        } else {
            render(controller.currentState())
        }
    }

    override fun onResume() {
        super.onResume()
        controller.onHostResume()
        if (controller.needsPermissionRequest() && !askedPermission) {
            requestLocationPermission()
        }
    }

    override fun onPause() {
        controller.onHostPause()
        super.onPause()
    }

    override fun onDestroy() {
        controller.release()
        super.onDestroy()
    }

    override fun onSaveInstanceState(outState: Bundle) {
        super.onSaveInstanceState(outState)
        outState.putBoolean(KEY_SESSION, latest.sessionWanted)
    }

    override fun onRequestPermissionsResult(
        requestCode: Int,
        permissions: Array<out String>,
        grantResults: IntArray,
    ) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults)
        if (requestCode != REQUEST_LOCATION) return
        val fine = checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) ==
            PackageManager.PERMISSION_GRANTED
        val coarse = checkSelfPermission(Manifest.permission.ACCESS_COARSE_LOCATION) ==
            PackageManager.PERMISSION_GRANTED
        controller.onPermissionResult(fine, coarse)
    }

    private fun bindViews() {
        statusText = findViewById(R.id.status_text)
        messageText = findViewById(R.id.message_text)
        startStop = findViewById(R.id.start_stop)
        settingsButton = findViewById(R.id.open_settings)
        detectedValue = findViewById(R.id.metric_detected)
        usedValue = findViewById(R.id.metric_used)
        accuracyValue = findViewById(R.id.metric_accuracy)
        coordsText = findViewById(R.id.coords_text)
        motionText = findViewById(R.id.motion_text)
        timeText = findViewById(R.id.time_text)
        skyPlot = findViewById(R.id.sky_plot)
        skyDetail = findViewById(R.id.sky_detail)
        usedOnly = findViewById(R.id.filter_used_only)
        sortSpinner = findViewById(R.id.sort_spinner)
        signalView = findViewById(R.id.signal_view)
        signalStats = findViewById(R.id.signal_stats)

        panels = listOf(
            findViewById(R.id.panel_overview),
            findViewById(R.id.panel_sky),
            findViewById(R.id.panel_satellites),
            findViewById(R.id.panel_signals),
        )
        tabs = listOf(
            findViewById(R.id.tab_overview),
            findViewById(R.id.tab_sky),
            findViewById(R.id.tab_satellites),
            findViewById(R.id.tab_signals),
        )
        tabs.forEachIndexed { index, button ->
            button.setOnClickListener { showTab(index) }
        }
        showTab(0)

        startStop.setOnClickListener {
            if (latest.sessionWanted) {
                controller.setSessionWanted(false)
            } else {
                askedPermission = false
                controller.setSessionWanted(true)
                if (!controller.hasFineLocation()) {
                    requestLocationPermission()
                } else {
                    controller.onHostResume()
                }
            }
        }
        settingsButton.setOnClickListener { openRelevantSettings() }

        skyPlot.onSatelliteTapped = { sat ->
            controller.selectSatellite(sat.key)
            showSatelliteDetails(sat)
        }

        adapter = SatelliteListAdapter(this)
        val list = findViewById<ListView>(R.id.satellite_list)
        list.adapter = adapter
        list.setOnItemClickListener { _, _, position, _ ->
            val sat = adapter.getItem(position)
            controller.selectSatellite(sat.key)
            showSatelliteDetails(sat)
        }

        usedOnly.setOnCheckedChangeListener { _, checked ->
            controller.setFilter(currentMask(), checked)
        }
        bindConstellationFilters()

        sortSpinner.adapter = ArrayAdapter(
            this,
            android.R.layout.simple_spinner_dropdown_item,
            listOf(
                getString(R.string.sort_default),
                getString(R.string.sort_cn0),
                getString(R.string.sort_elevation),
                getString(R.string.sort_svid),
            ),
        )
        sortSpinner.onItemSelectedListener = object : AdapterView.OnItemSelectedListener {
            override fun onItemSelected(parent: AdapterView<*>?, view: View?, position: Int, id: Long) {
                controller.setSortMode(
                    when (position) {
                        1 -> SortMode.CN0
                        2 -> SortMode.ELEVATION
                        3 -> SortMode.SVID
                        else -> SortMode.DEFAULT
                    },
                )
            }

            override fun onNothingSelected(parent: AdapterView<*>?) = Unit
        }
    }

    private fun bindConstellationFilters() {
        val row = findViewById<LinearLayout>(R.id.filter_row)
        val labels = listOf(
            1 to "G",
            3 to "R",
            6 to "E",
            5 to "C",
            4 to "J",
            7 to "I",
            2 to "S",
            0 to "?",
        )
        for ((constellation, label) in labels) {
            val box = CheckBox(this)
            box.text = label
            box.isChecked = true
            box.setTextColor(GnssFormat.color(constellation))
            box.setOnCheckedChangeListener { _, _ ->
                controller.setFilter(currentMask(), usedOnly.isChecked)
            }
            box.tag = constellation
            row.addView(box)
        }
    }

    private fun currentMask(): Int {
        val row = findViewById<LinearLayout>(R.id.filter_row)
        var mask = 0
        for (i in 0 until row.childCount) {
            val box = row.getChildAt(i) as CheckBox
            if (box.isChecked) {
                mask = mask or (1 shl (box.tag as Int))
            }
        }
        return mask
    }

    private fun showTab(index: Int) {
        panels.forEachIndexed { i, panel ->
            panel.visibility = if (i == index) View.VISIBLE else View.GONE
        }
    }

    private fun requestLocationPermission() {
        askedPermission = true
        requestPermissions(
            arrayOf(
                Manifest.permission.ACCESS_FINE_LOCATION,
                Manifest.permission.ACCESS_COARSE_LOCATION,
            ),
            REQUEST_LOCATION,
        )
    }

    private fun openRelevantSettings() {
        val intent = if (latest.status == SessionStatus.LOCATION_DISABLED) {
            Intent(Settings.ACTION_LOCATION_SOURCE_SETTINGS)
        } else {
            Intent(
                Settings.ACTION_APPLICATION_DETAILS_SETTINGS,
                Uri.fromParts("package", packageName, null),
            )
        }
        startActivity(intent)
    }

    private fun render(state: GnssUiState) {
        statusText.text = state.message
        messageText.text = when {
            !state.hasFrame && state.listening -> getString(R.string.empty_searching)
            !state.hasFrame -> getString(R.string.empty_no_data)
            else -> getString(R.string.aggregation_note)
        }
        startStop.text = getString(if (state.sessionWanted) R.string.action_stop else R.string.action_start)
        settingsButton.visibility = if (
            state.status == SessionStatus.LOCATION_DISABLED ||
            state.status == SessionStatus.NO_PERMISSION ||
            state.status == SessionStatus.APPROXIMATE_ONLY
        ) {
            View.VISIBLE
        } else {
            View.GONE
        }

        detectedValue.text = state.uniqueDetected.toString()
        usedValue.text = state.uniqueUsed.toString()
        accuracyValue.text = GnssFormat.meters(this, state.accuracyM)
        coordsText.text = getString(
            R.string.coords_block,
            GnssFormat.coord(this, state.latitudeDeg),
            GnssFormat.coord(this, state.longitudeDeg),
            GnssFormat.altitude(this, state.altitudeM),
        )
        motionText.text = getString(
            R.string.motion_block,
            GnssFormat.speed(this, state.speedKmh),
            GnssFormat.degrees(this, state.bearingDeg ?: Float.NaN, state.bearingDeg != null),
        )
        val ttff = state.ttffMs?.let { getString(R.string.ttff_value, it) } ?: GnssFormat.dash(this)
        val first = state.timeToFirstLocationMs?.let { getString(R.string.first_location_value, it) }
            ?: GnssFormat.dash(this)
        timeText.text = getString(
            R.string.time_block,
            GnssFormat.age(this, state.locationAgeMs),
            ttff,
            first,
        )

        skyPlot.satellites = state.satellites
        skyPlot.selectedKey = state.selectedKey
        val selected = state.satellites.firstOrNull { it.key == state.selectedKey }
        skyDetail.text = if (selected == null) {
            getString(R.string.sky_hint)
        } else {
            satelliteSummary(selected)
        }

        adapter.items = state.satellites
        signalView.satellites = state.satellites
        signalView.history = state.history
        signalView.selectedKey = state.selectedKey
        signalStats.text = if (state.historyStats.hasData) {
            getString(
                R.string.history_stats,
                state.historyStats.meanDbHz,
                state.historyStats.minDbHz,
                state.historyStats.maxDbHz,
                state.historyStats.sampleCount,
            )
        } else {
            getString(R.string.history_empty)
        }
    }

    private fun satelliteSummary(sat: SatelliteRow): String {
        return getString(
            R.string.sat_detail_short,
            GnssFormat.prefix(sat.constellation),
            sat.svid,
            GnssFormat.constellationName(this, sat.constellation),
            GnssFormat.cn0(this, sat.cn0DbHz),
            sat.signals.size,
        )
    }

    private fun showSatelliteDetails(sat: SatelliteRow) {
        val body = StringBuilder()
        body.append(satelliteSummary(sat)).append('\n')
        body.append(
            getString(
                R.string.sat_detail_flags,
                getString(if (sat.usedInFix) R.string.used_yes else R.string.used_no),
                getString(if (sat.hasEphemeris) R.string.flag_yes else R.string.flag_no),
                getString(if (sat.hasAlmanac) R.string.flag_yes else R.string.flag_no),
            ),
        )
        body.append('\n')
        sat.signals.forEachIndexed { index, signal ->
            body.append(
                getString(
                    R.string.signal_detail_row,
                    index + 1,
                    GnssFormat.cn0(this, signal.cn0DbHz.takeIf { it.isFinite() }),
                    GnssFormat.frequencyMhz(this, signal.carrierFrequencyHz),
                    getString(if (signal.usedInFix) R.string.used_yes else R.string.used_no),
                ),
            )
            body.append('\n')
        }
        AlertDialog.Builder(this)
            .setTitle(R.string.sat_detail_title)
            .setMessage(body.toString())
            .setPositiveButton(android.R.string.ok, null)
            .show()
    }

    companion object {
        private const val REQUEST_LOCATION = 42
        private const val KEY_SESSION = "session_wanted"
    }
}
