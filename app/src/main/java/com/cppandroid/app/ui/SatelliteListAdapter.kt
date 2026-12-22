package com.cppandroid.app.ui

import android.content.Context
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.BaseAdapter
import android.widget.ProgressBar
import android.widget.TextView
import com.cppandroid.app.R
import com.cppandroid.app.gnss.SatelliteRow

class SatelliteListAdapter(private val context: Context) : BaseAdapter() {
    var items: List<SatelliteRow> = emptyList()
        set(value) {
            field = value
            notifyDataSetChanged()
        }

    override fun getCount(): Int = items.size
    override fun getItem(position: Int): SatelliteRow = items[position]
    override fun getItemId(position: Int): Long = items[position].key

    override fun getView(position: Int, convertView: View?, parent: ViewGroup): View {
        val view = convertView ?: LayoutInflater.from(context).inflate(R.layout.item_satellite, parent, false)
        val sat = items[position]
        view.findViewById<TextView>(R.id.sat_title).text = context.getString(
            R.string.sat_row_title,
            GnssFormat.prefix(sat.constellation),
            sat.svid,
            GnssFormat.constellationName(context, sat.constellation),
        )
        view.findViewById<TextView>(R.id.sat_meta).text = context.getString(
            R.string.sat_row_meta,
            GnssFormat.degrees(context, sat.azimuthDeg, sat.geometryValid),
            GnssFormat.degrees(context, sat.elevationDeg, sat.geometryValid),
            GnssFormat.cn0(context, sat.cn0DbHz),
            GnssFormat.frequencyMhz(context, sat.carrierFrequencyHz),
            context.getString(if (sat.usedInFix) R.string.used_yes else R.string.used_no),
            sat.signals.size,
        )
        val bar = view.findViewById<ProgressBar>(R.id.sat_cn0_bar)
        val cn0 = sat.cn0DbHz
        bar.progress = if (cn0 == null) 0 else cn0.toInt().coerceIn(0, 50)
        view.findViewById<View>(R.id.sat_swatch).setBackgroundColor(GnssFormat.color(sat.constellation))
        return view
    }
}
