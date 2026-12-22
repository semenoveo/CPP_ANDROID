package com.cppandroid.app.ui

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.util.AttributeSet
import android.view.MotionEvent
import android.view.View
import com.cppandroid.app.gnss.SatelliteRow
import kotlin.math.hypot
import kotlin.math.min

class SkyPlotView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null,
) : View(context, attrs) {

    var satellites: List<SatelliteRow> = emptyList()
        set(value) {
            field = value
            invalidate()
        }

    var selectedKey: Long? = null
        set(value) {
            field = value
            invalidate()
        }

    var onSatelliteTapped: ((SatelliteRow) -> Unit)? = null

    private val gridPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 2f
        color = 0xFF546E7A.toInt()
    }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = 0xFFECEFF1.toInt()
        textAlign = Paint.Align.CENTER
        textSize = 28f
    }
    private val labelPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = 0xFFECEFF1.toInt()
        textAlign = Paint.Align.CENTER
        textSize = 22f
    }
    private val fillPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.FILL
    }
    private val strokePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 3f
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val cx = width / 2f
        val cy = height / 2f
        val radius = min(width, height) / 2f - 36f
        if (radius <= 0f) return

        canvas.drawColor(0xFF102027.toInt())
        for (elevation in intArrayOf(0, 30, 60)) {
            val ring = radius * (90 - elevation) / 90f
            canvas.drawCircle(cx, cy, ring, gridPaint)
        }
        canvas.drawCircle(cx, cy, 4f, gridPaint)
        canvas.drawLine(cx, cy - radius, cx, cy + radius, gridPaint)
        canvas.drawLine(cx - radius, cy, cx + radius, cy, gridPaint)
        canvas.drawText("N", cx, cy - radius - 8f, textPaint)
        canvas.drawText("S", cx, cy + radius + 28f, textPaint)
        canvas.drawText("E", cx + radius + 18f, cy + 8f, textPaint)
        canvas.drawText("W", cx - radius - 18f, cy + 8f, textPaint)

        for (sat in satellites) {
            if (!sat.geometryValid) continue
            val x = cx + sat.skyX * radius
            val y = cy + sat.skyY * radius
            val color = GnssFormat.color(sat.constellation)
            val marker = 16f
            if (sat.usedInFix) {
                fillPaint.color = color
                canvas.drawCircle(x, y, marker, fillPaint)
            } else {
                strokePaint.color = color
                canvas.drawCircle(x, y, marker, strokePaint)
            }
            if (sat.key == selectedKey) {
                strokePaint.color = 0xFFFFFFFF.toInt()
                canvas.drawCircle(x, y, marker + 6f, strokePaint)
            }
            val label = GnssFormat.prefix(sat.constellation) + sat.svid
            canvas.drawText(label, x, y - marker - 6f, labelPaint)
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (event.action != MotionEvent.ACTION_UP) return true
        val cx = width / 2f
        val cy = height / 2f
        val radius = min(width, height) / 2f - 36f
        var best: SatelliteRow? = null
        var bestDist = 48f
        for (sat in satellites) {
            if (!sat.geometryValid) continue
            val x = cx + sat.skyX * radius
            val y = cy + sat.skyY * radius
            val dist = hypot(event.x - x, event.y - y)
            if (dist < bestDist) {
                bestDist = dist
                best = sat
            }
        }
        if (best != null) {
            onSatelliteTapped?.invoke(best)
            performClick()
        }
        return true
    }

    override fun performClick(): Boolean {
        super.performClick()
        return true
    }
}
