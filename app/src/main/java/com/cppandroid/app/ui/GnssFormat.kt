package com.cppandroid.app.ui

import android.content.Context
import com.cppandroid.app.R
import java.util.Locale

object GnssFormat {
    fun dash(context: Context): String = context.getString(R.string.value_unknown)

    fun constellationName(context: Context, constellation: Int): String {
        val id = when (constellation) {
            1 -> R.string.constellation_gps
            2 -> R.string.constellation_sbas
            3 -> R.string.constellation_glonass
            4 -> R.string.constellation_qzss
            5 -> R.string.constellation_beidou
            6 -> R.string.constellation_galileo
            7 -> R.string.constellation_navic
            else -> R.string.constellation_unknown
        }
        return context.getString(id)
    }

    fun prefix(constellation: Int): String = when (constellation) {
        1 -> "G"
        2 -> "S"
        3 -> "R"
        4 -> "J"
        5 -> "C"
        6 -> "E"
        7 -> "I"
        else -> "?"
    }

    fun color(constellation: Int): Int = when (constellation) {
        1 -> 0xFF3DDC84.toInt()
        2 -> 0xFFB0BEC5.toInt()
        3 -> 0xFFFF5252.toInt()
        4 -> 0xFFCE93D8.toInt()
        5 -> 0xFFFFC107.toInt()
        6 -> 0xFF448AFF.toInt()
        7 -> 0xFF26C6DA.toInt()
        else -> 0xFF90A4AE.toInt()
    }

    fun degrees(context: Context, value: Float, valid: Boolean): String {
        if (!valid || !value.isFinite()) return dash(context)
        return String.format(Locale.US, "%.1f°", value)
    }

    fun cn0(context: Context, value: Float?): String {
        if (value == null || !value.isFinite()) return dash(context)
        return String.format(Locale.US, "%.1f", value)
    }

    fun frequencyMhz(context: Context, hz: Double?): String {
        if (hz == null || !hz.isFinite() || hz <= 0.0) return dash(context)
        return String.format(Locale.US, "%.3f", hz / 1_000_000.0)
    }

    fun coord(context: Context, value: Double?): String {
        if (value == null || !value.isFinite()) return dash(context)
        return String.format(Locale.US, "%.6f", value)
    }

    fun meters(context: Context, value: Float?): String {
        if (value == null || !value.isFinite()) return dash(context)
        return String.format(Locale.US, "%.1f м", value)
    }

    fun altitude(context: Context, value: Double?): String {
        if (value == null || !value.isFinite()) return dash(context)
        return String.format(Locale.US, "%.1f м", value)
    }

    fun speed(context: Context, value: Float?): String {
        if (value == null || !value.isFinite()) return dash(context)
        return String.format(Locale.US, "%.1f км/ч", value)
    }

    fun age(context: Context, ageMs: Long?): String {
        if (ageMs == null) return dash(context)
        return String.format(Locale.US, "%.1f с", ageMs / 1000.0)
    }
}
